<?php
// $Id$

// width of the row label columns in the day and week views
$first_last_width = 1;  // (%)
$column_hidden_width  = 0;  // (%) width of the column for hidden days (set to 0 for no column at all; 1 for a narrow column);
                            //     when $times_along_top is TRUE, hidden days (rows) are not shown at all


							

//KTH

/**************************************
Funktion som hämtar perioder för arean, ny tabell i databasen
**************************************/
function get_periods($area_id,&$areaperiods) {

	$sql = "SELECT start_time, end_time
		FROM kth_periods
		WHERE area_id = $area_id
		ORDER by start_time";
	$res = sql_query($sql);
	if (isset($res)) {
		for ($i = 0; ($row = sql_row_keyed($res, $i)); $i++) {
			//echo $row["start_time"] . "&nbsp;-&nbsp;" . $row["end_time"];
			$areaperiods[$i] = $row["start_time"] . "&nbsp;-&nbsp;" . $row["end_time"];
		}
	}
}

/**************************************
Funktion som hämtar slotens riktiga starttid från periodtabellen(på bokningen är det 12:00, 12:01 etc)
**************************************/
function get_period_slot_starttime($area_id,$slotnr) {

	$sql = "SELECT start_time, end_time
		FROM kth_periods
		WHERE area_id = $area_id
		ORDER by start_time";
	$res = sql_query($sql);
	if (isset($res)) {
		for ($i = 0; ($row = sql_row_keyed($res, $i)); $i++) {
			if ($i == $slotnr) {
				//echo $row["start_time"];
				return $row["start_time"];
				break;
			}
		}
	}
}

/**************************************
Funktion som sätter bokningen som confirmable 
om tiden just nu är inom intervallet (15 min före o efter bokningens starttid)
**************************************/
function checkifconfirmable($id) {
	//
	global $area, $enable_periods;
	$today = date("Y-m-d H:i:s");
	$sql = "SELECT start_time, end_time, name, repeat_id,
			E.id AS entry_id, type,
			E.description AS entry_description, status,
			E.create_by AS entry_create_by
		FROM mrbs_entry E
		WHERE E.id = $id";
	$res = sql_query($sql);
	if (isset($res)) {
		for ($i = 0; ($row = sql_row_keyed($res, $i)); $i++) {
			$status = $row["status"];
			//om periods så är bookingdate 12:00, 12:01 etc.. hämta periodens starttid från periodtabellen istället
			if ($enable_periods) {
				$period_slot_starttime = get_period_slot_starttime($area,1 * date("i",$row["start_time"]));
				$bookingdate = date("Y-m-d",$row["start_time"]) . $period_slot_starttime;
			} else {
				$bookingdate = date("Y-m-d H:i:s",$row["start_time"]);
			}
		}
	}
	$confirmtimestart = date("Y-m-d H:i:s",strtotime($bookingdate. " -" . CONFIRM_MINUTES ." minutes"));
	$confirmtimeend = date("Y-m-d H:i:s",strtotime($bookingdate. " +" . CONFIRM_MINUTES ." minutes"));
	//Status:
	//Tentative = 4
	//Confirmed = 0
	$confirmable = FALSE;
	if ( $status == 4 && $today > $confirmtimestart && $today < $confirmtimeend) {
		$confirmable = TRUE;
	}
	return $confirmable;
}

//KTH
/**************************************
Funktion som tar bort bokningar där 
tiden gått ut och ingen confirm gjorts

Se till att de sparas i "no-show" för att kunna räkna dem som bokning när kontroll av policies görs
**************************************/
function deletetentativebookings() {
	global $area, $enable_periods;
	
	//om det är perioder så måste starttime hämtas från periodtabellen
	$today = date("Y-m-d H:i:s");
	$todayinseconds = strtotime(date($today));
	$confirm_seconds = CONFIRM_MINUTES * 60;
	//Status:
	//Tentative = 4
	//Confirmed = 0
	
	if ($enable_periods) {
		$sql_no_show= "INSERT INTO mrbs_entry_no_show(start_time, end_time, entry_type, repeat_id, room_id, timestamp, create_by, modified_by, name, type, description, status, reminded, info_time, info_user, info_text, ical_uid, ical_sequence, ical_recur_id)
				SELECT start_time, end_time, entry_type, repeat_id, room_id, timestamp, create_by, modified_by, name, type, mrbs_entry.description, status, reminded, info_time, info_user, info_text, ical_uid, ical_sequence, ical_recur_id FROM mrbs_entry
				INNER JOIN mrbs_room ON mrbs_entry.room_id = mrbs_room.id 
				INNER JOIN mrbs_area ON mrbs_room.area_id = mrbs_area.id 
				INNER JOIN kth_periods ON DATE_FORMAT(FROM_UNIXTIME(mrbs_entry.start_time),'%h:%i') = kth_periods.entry_start_time 
				WHERE status = 4 
				AND type = 'I'
				AND mrbs_area.id = $area 
				AND addtime (DATE_FORMAT(concat(DATE_FORMAT(FROM_UNIXTIME(mrbs_entry.start_time),'%Y-%m-%d'),\" \", kth_periods.start_time),'%Y-%m-%d %H:%i'),'00:" . CONFIRM_MINUTES . "') < now() 
				AND kth_periods.area_id = $area";
		$sql= "DELETE mrbs_entry 
				FROM mrbs_entry
				INNER JOIN mrbs_room ON mrbs_entry.room_id = mrbs_room.id 
				INNER JOIN mrbs_area ON mrbs_room.area_id = mrbs_area.id 
				INNER JOIN kth_periods ON DATE_FORMAT(FROM_UNIXTIME(mrbs_entry.start_time),'%h:%i') = kth_periods.entry_start_time 
				WHERE status = 4 
				AND type = 'I'
				AND mrbs_area.id = $area 
				AND addtime (DATE_FORMAT(concat(DATE_FORMAT(FROM_UNIXTIME(mrbs_entry.start_time),'%Y-%m-%d'),\" \", kth_periods.start_time),'%Y-%m-%d %H:%i'),'00:" . CONFIRM_MINUTES . "') < now() 
				AND kth_periods.area_id = $area";
	} else {
		$sql_no_show = "INSERT INTO mrbs_entry_no_show(start_time, end_time, entry_type, repeat_id, room_id, timestamp, create_by, modified_by, name, type, description, status, reminded, info_time, info_user, info_text, ical_uid, ical_sequence, ical_recur_id)
				SELECT start_time, end_time, entry_type, repeat_id, room_id, timestamp, create_by, modified_by, name, type, mrbs_entry.description, status, reminded, info_time, info_user, info_text, ical_uid, ical_sequence, ical_recur_id FROM mrbs_entry
				INNER JOIN mrbs_room ON mrbs_entry.room_id = mrbs_room.id
				INNER JOIN mrbs_area ON mrbs_room.area_id = mrbs_area.id
				WHERE status = 4
				AND type = 'I'
				AND mrbs_area.id = $area
				AND start_time + $confirm_seconds < $todayinseconds";
		$sql = "DELETE mrbs_entry FROM mrbs_entry
				INNER JOIN mrbs_room ON mrbs_entry.room_id = mrbs_room.id
				INNER JOIN mrbs_area ON mrbs_room.area_id = mrbs_area.id
				WHERE status = 4
				AND type = 'I'
				AND mrbs_area.id = $area
				AND start_time + $confirm_seconds < $todayinseconds";
	}
	$res_no_show = sql_query($sql_no_show);
	$res = sql_query($sql);
	if (isset($res)) {
	}
}

//KTH
/**************************************
Funktion som tar bort bokningsbara "B"-bokningar där 
tiden gått ut och ingen bokning gjorts

**************************************/
function deletebookablebookings() {
	global $area;
	
	$currenttime = date("Y-m-d H:i:s");
	$currenttimeinseconds = strtotime(date($currenttime));
	//Status:
	//Tentative = 4
	//Confirmed = 0
	$sql = "DELETE mrbs_entry FROM mrbs_entry
				INNER JOIN mrbs_room ON mrbs_entry.room_id = mrbs_room.id
				INNER JOIN mrbs_area ON mrbs_room.area_id = mrbs_area.id
				WHERE type = 'B'
				AND mrbs_area.id = $area
				AND start_time < $currenttimeinseconds";
	$res = sql_query($sql);
	if (isset($res)) {
      //TODO ta bort bokningen i exchange
      
	}
}

//KTH
/**************************************
Funktion som tar bort bokningsbara "B"-bokningar
för samma dag och samma instructor
när någon bokar en tid

**************************************/
function deleteotherbookablebookingssameday($inserted_entryid, $old_id) {
	$sql = "SELECT room_id, instructor, date(from_unixtime(start_time)) as dayofbooking 
          FROM mrbs_entry
				  WHERE id = $inserted_entryid";
  $res = sql_query($sql);
  if (isset($res)) {
		for ($i = 0; ($row = sql_row_keyed($res, $i)); $i++) {
      $room_id = $row["room_id"];
      $instructor = $row["instructor"];
      $startofdday = $row["dayofbooking"] . ' 00:00:00';
      $endofdday = $row["dayofbooking"] . ' 23:59:59';
    }
    $sql = "DELETE FROM mrbs_entry
				    WHERE from_unixtime(start_time) > '$startofdday'
            AND from_unixtime(start_time) < '$endofdday'
            AND instructor = '$instructor'
            AND id != $inserted_entryid
            AND id != $old_id
            AND type = 'B'";

    if($environment == 'development') {
      error_log("MRBS, deleteothertbookablebookingssameday: $sql");
    }
    
    $res = sql_query($sql);
    if (isset($res)) {
        //TODO ta bort bokningen i exchange  
    }
	}
}

//KTH
/**************************************
Funktion som kontrollerar om 
sloten är tillgänglig

NY! 191003
Om inte bokning finns så ska sloten vara otillgänglig!
Om bokning finns med type="B" så ska sloten vara bokningsbar

**************************************/
function checkifslotenabled($area, $room_id, $month, $day, $year, $s) {

	//$s = sekunder från midnatt (exvis 28800 = kl 08:00) Första = morningstarts från area i databasen
	//om det är perioder så är morningstarts = 12
	//anpassa så att kollen för om tiden på dan gått ut hämtas från periodtabellen i databasen om det är en periodarea ($enable_periods)
	//$day = dagen i månaden (exvis 29), hämta veckodag utifrån hela datumet
	global $enable_periods;
	global $min_create_ahead_enabled, $min_create_ahead_secs;
  global $max_create_ahead_enabled, $max_create_ahead_secs;
  //191003
  global $resolution;
  global $default_bookings_open;
  global $user;
  global $latecancel;
  global $max_active_bookings_enabled, $max_active_bookings;

  $is_admin = (authGetUserLevel($user) >= 2);

	$weekday = date('w', strtotime($year .'-' . $month .'-' . $day ));
	$slotdate = date('Y-m-d',strtotime($year .'-' . $month .'-' . $day ));
	$disabled = FALSE;

	//kolla om slotens tid ligger mer än en timme före aktuellt datum o tid, stäng den i så fall
	//om det är period så kan starttiden hämtas genom att kontrollera slotens sekunder över 12.
	//exvis om 
	//$s = 12:00 => period 2
	//$s = 12:01 => period 2 etc.
	
	$today = date("Y-m-d H:i:s");
	$todayinseconds = strtotime(date($today));
	if ($enable_periods) {
		$period_slot_starttime = get_period_slot_starttime($area,1 * date(gmdate("i", $s)));
		//echo "<br>";
		//echo 1 * date(gmdate("i", $s)) . "<br>";
		$slotinseconds = strtotime(date($slotdate . " " . $period_slot_starttime));
	} else {
		$slotinseconds = strtotime(date($slotdate . " " . gmdate("H:i:s", $s)));//gör om starttiden till hh:mm:ss
  }
  
	if (($todayinseconds - 3600 > $slotinseconds) && !$is_admin) {
    //echo $todayinseconds - 3600;echo "<br>" ;echo $slotinseconds;exit;
		$disabled = TRUE;
	}
	//tillbaks till vanlig slot om det varit periods
	$slotinseconds = strtotime(date($slotdate . " " . gmdate("H:i:s", $s)));//gör om starttiden till hh:mm:ss
  
  //191003
  //Kolla om sloten ligger inom intervallet för morningstarts/eveningends för rum och dag.
  $res_room_morning_starts = get_room_morningstarts_day($room_id, date('w', strtotime($year .'-' . $month .'-' . $day)));
  if ($res_room_morning_starts === FALSE) {
    trigger_error(sql_error(), E_USER_WARNING);
  }
  if (sql_count($res_room_morning_starts) == 0) {
    $room_morning_starts_seconds = strtotime(date($slotdate . " " . gmdate("H:i:s", (00 * 60 + 00) * 60)));
  } else {
    for ($i = 0; ($row = sql_row_keyed($res_room_morning_starts, $i)); $i++) {
      $room_morning_starts_seconds = strtotime(date($slotdate . " " . gmdate("H:i:s", ($row['morningstarts'] * 60 + $row['morningstarts_minutes']) * 60)));;
    }
  }

  $res_room_evening_ends = get_room_eveningends_day($room_id, date('w', strtotime($year .'-' . $month .'-' . $day)));
  if ($res_room_evening_ends === FALSE) {
    trigger_error(sql_error(), E_USER_WARNING);
  }
  if (sql_count($res_room_evening_ends) == 0){
    $room_evening_ends_seconds = strtotime(date($slotdate . " " . gmdate("H:i:s", (23 * 60 + 59) * 60)));
  } else {
    for ($i = 0; ($row = sql_row_keyed($res_room_evening_ends, $i)); $i++) {
      $room_evening_ends_seconds = strtotime(date($slotdate . " " . gmdate("H:i:s", ($row['eveningends'] * 60 + $row['eveningends_minutes']) * 60)));
    }
  }
  if ($disabled == FALSE) {  
    if (isset($slotinseconds)){ // om inställning är på perioder så kan slotinseconds bli NULL. Hur sätta/kontrollera perioders tillgänglighet?
      if ($slotinseconds !="") {
        if ($room_morning_starts_seconds > $slotinseconds) {
          $disabled = TRUE;
        }
        if ($room_evening_ends_seconds + $resolution <= $slotinseconds) {
          $disabled = TRUE;
        }
      }
    }
  }

  //kolla om det finns en stängd period på arean som gäller för aktuell slot.
	if ($disabled == FALSE) {
		if (isset($slotinseconds)){ // om inställning är på perioder så kan slotinseconds bli NULL. Hur sätta/kontrollera perioders tillgänglighet?
			if ($slotinseconds !="") {
				$sql = "SELECT * FROM mrbs_kth_closed_periods
                WHERE
                from_date <= '$slotdate'
                AND
                to_date >= '$slotdate'
                AND area_id = $area";            
				$res = sql_query($sql);
				if (isset($res)) {
					for ($i = 0; ($row = sql_row_keyed($res, $i)); $i++) {
						$disabled = TRUE;
					}
				}
			}
		}
  }

	//kolla om sloten är tillgänglig för veckodagen, dvs om det är gjort en type C(closed) adminbokning så är tiden stängd
	if ($disabled == FALSE) {
		if (isset($slotinseconds)){ // om inställning är på perioder så kan slotinseconds bli NULL. Hur sätta/kontrollera perioders tillgänglighet?
			if ($slotinseconds !="") {
				$sql = "SELECT * FROM mrbs_entry
					   WHERE room_id = $room_id
						 AND start_time <= $slotinseconds
						 AND end_time > $slotinseconds
             AND type = \"C\"";             
				$res = sql_query($sql);
				if (isset($res)) {
					for ($i = 0; ($row = sql_row_keyed($res, $i)); $i++) {
						$disabled = TRUE;
					}
				}
			}
		}
  }
  
  //NY! 191003
  //om det inte finns en bokning type == "B" så ska tiden vara disabled om det inte är en type == "I"
  //Genomför bara om settings för bokningar är att de ska vara stängda som default($default_bookings_open = false)
  //Admin alltid enabled
  if (!$default_bookings_open && !$is_admin) {
    if ($disabled == FALSE) {
      if (isset($slotinseconds)){ // om inställning är på perioder så kan slotinseconds bli NULL. Hur sätta/kontrollera perioders tillgänglighet?
        if ($slotinseconds !="") {
          $sql = "SELECT * FROM mrbs_entry
              WHERE room_id = $room_id
              AND start_time <= $slotinseconds
              AND end_time > $slotinseconds
              AND type = \"B\"";
          $res = sql_query($sql);
          if (isset($res)) {
            if (sql_count($res)>0) {
              //Bokning "B" finns => slot enabled
            } else {
              $sql = "SELECT * FROM mrbs_entry
              WHERE room_id = $room_id
              AND start_time <= $slotinseconds
              AND end_time > $slotinseconds
              AND type = \"I\"";
              $res = sql_query($sql);
              if (isset($res)) {
                if (sql_count($res)==0) {
                  //Ingen "I" bokning finns => slot disabled
                  $disabled = TRUE;
                }
              }
              //echo "disabled = true " . gmdate("H:i:s", $s);
            }
          }
        }
      }
    }
  }
	
	//Kolla om sloten bryter mot bokningspolicy om minimum book in advance
	if ($disabled == FALSE && !$is_admin) {
		$now = ($enable_periods) ? mktime(0, 0, 0) : time();
		if ($min_create_ahead_enabled)
		{
		  if ($enable_periods)
		  {
			  $min_create_ahead_secs -=  $min_create_ahead_secs % SECONDS_PER_DAY;
		  }
		  $min_create_ahead = $min_create_ahead_secs;
		  if (($slotinseconds - $now) < $min_create_ahead)
		  {
        toTimeString($min_create_ahead, $units);
        $errors[] = get_vocab('min_create_time_before', $min_create_ahead, $units);
        $disabled = TRUE;
		  }
		}
	}
	
	//Kolla om sloten bryter mot bokningspolicy om maximum book in advance
	if ($disabled == FALSE && !$is_admin) {
		$now = ($enable_periods) ? mktime(0, 0, 0) : time();
		if ($max_create_ahead_enabled)
		{
			if ($enable_periods)
			{
			  $max_create_ahead_secs -=  $max_create_ahead_secs % SECONDS_PER_DAY;
			}
			$max_create_ahead = $max_create_ahead_secs;
			if (($slotinseconds - $now) > $max_create_ahead)
			{
        toTimeString($max_create_ahead, $units);
        $errors[] = get_vocab('max_create_time_before', $max_create_ahead, $units);
        $disabled = TRUE;
			}
		}
  }
  
  //TODO Kolla om användaren redan har max antal tillåtna aktiva bokningar ($max_active_bookings_enabled = TRUE, $max_active_bookings = 1)
  if ($disabled == FALSE) {
		if ($max_active_bookings_enabled && !$is_admin)
		{
      $sql = "SELECT *
              FROM mrbs_entry E, mrbs_room R
              WHERE E.start_time > UNIX_TIMESTAMP()
                 AND E.create_by='" . sql_escape($user) . "'
                 AND E.room_id=R.id
                 AND R.disabled=0";

      $res = sql_query($sql);
      if (isset($res)) {
        if (sql_count($res) >= $max_active_bookings) {
          $disabled = TRUE;
        }
      }
		}
  }
	//slut bokningspolicy
	return $disabled;
}		

function is_closed_period($area, $month, $day, $year) {
  $closed = FALSE;
  $slotdate = date('Y-m-d',strtotime($year .'-' . $month .'-' . $day ));
  $sql = "SELECT * FROM mrbs_kth_closed_periods
                WHERE
                from_date <= '$slotdate'
                AND
                to_date >= '$slotdate'
                AND area_id = $area";            
  $res = sql_query($sql);
  if (isset($res)) {
    for ($i = 0; ($row = sql_row_keyed($res, $i)); $i++) {
      $closed = TRUE;
    }
  }
  return $closed;
}

function get_closed_period($area, $month, $day, $year) {
  $closed = FALSE;
  $slotdate = date('Y-m-d',strtotime($year .'-' . $month .'-' . $day ));
  $sql = "SELECT * FROM mrbs_kth_closed_periods
                WHERE
                from_date <= '$slotdate'
                AND
                to_date >= '$slotdate'
                AND area_id = $area";            
  $res = sql_query($sql);
  return $res;
}

function map_add_booking ($row, &$column, $am7, $pm7)
{
  // Enters the contents of the booking found in $row into $column, which is
  // a column of the map of the bookings being prepared ready for display.
  //
  // $column    the column of the map that is being prepared (see below)
  // $row       a booking from the database
  // $am7       the start of the first slot of the booking day (Unix timestamp)
  // $pm7       the start of the last slot of the booking day (Unix timestamp)
  
  // $row is expected to have the following field names, when present:
  //       room_id
  //       start_time
  //       end_time
  //       name
  //       repeat_id
  //       entry_id
  //       type
  //       entry_description
  //       entry_create_by
  //       status
  
  // $column is a column of the map of the screen that will be displayed
  // It looks like:
  //     $column[s][n][id]
  //                  [is_repeat]
  //                  [is_multiday_start]  a boolean indicating if the booking stretches
  //                                       beyond the day start
  //                  [is_multiday_end]    a boolean indicating if the booking stretches
  //                                          beyond the day end
  //                  [color]
  //                  [data]
  //                  [long_descr]
  //                  [create_by]
  //                  [room_id]
  //                  [start_time]
  //                  [slots]
  //                  [status]
  
  // s is the number of nominal seconds (ie ignoring DST changes] since the
  // start of the calendar day which has the start of the booking day
  
  // slots records the duration of the booking in number of time slots.
  // Used to calculate how high to make the block used for clipping
  // overflow descriptions.

  // Fill in the map for this meeting. Start at the meeting start time,
  // or the day start time, whichever is later. End one slot before the
  // meeting end time (since the next slot is for meetings which start then),
  // or at the last slot in the day, whichever is earlier.
  // Time is of the format HHMM without leading zeros.
  //
  // [n] exists because it's possible that there may be multiple bookings
  // in the same time slot.   Normally this won't be the case.   However it
  // can arise legitimately if you increase the resolution, or shift the 
  // displayed day.   For example if you previously had a resolution of 1800 
  // seconds you might have a booking (A) for 1000-1130 and another (B) for 1130-1230.
  // If you then increase the resolution to 3600 seconds, these two bookings 
  // will both occupy the 1100-1200 time slot.   [n] starts at 0.   For
  // the example above the map for the room would look like this
  //
  //       0  1
  // 1000  A
  // 1100  A  B
  // 1200  B
  //
  // Adjust the starting and ending times so that bookings which don't
  // start or end at a recognized time still appear.
  
  global $resolution;
  global $is_private_field;
  
  $user = getUserName();
  if (is_private_event($row['status'] & STATUS_PRIVATE) &&
         !getWritable($row['entry_create_by'], $user, $row['room_id']))
  {
    $row['status'] |= STATUS_PRIVATE;   // Set the private bit
    if ($is_private_field['entry.name'])
    {
      $row['name']= "[".get_vocab('unavailable')."]";
    }
    if ($is_private_field['entry.description'])
    {
      $row['entry_description']= "[".get_vocab('unavailable')."]";
    }
  }
  else
  {
    $row['status'] &= ~STATUS_PRIVATE;  // Clear the private bit
  }

  $is_multiday_start = ($row['start_time'] < $am7);
  $is_multiday_end = ($row['end_time'] > ($pm7 + $resolution));
              
  $start_t = max(round_t_down($row['start_time'], $resolution, $am7), $am7);
  $end_t = min(round_t_up($row['end_time'], $resolution, $am7) - $resolution, $pm7);
  
  // calculate the times used for indexing - we index by nominal seconds since the start
  // of the calendar day which has the start of the booking day
  $start_s = nominal_seconds($start_t);
  $end_s = nominal_seconds($end_t);
  
  for ($s = $start_s; $s <= $end_s; $s += $resolution)
  { 
    // find the first free index (in case there are multiple bookings in a timeslot)
    $n = 0;
    while (!empty($column[$s][$n]["id"]))
    {
      $n++;
    }
    
    // fill in the id, type and start time
    $column[$s][$n]["id"] = $row['entry_id'];
    $column[$s][$n]["is_repeat"] = isset($row['repeat_id']);
    $column[$s][$n]["is_multiday_start"] = $is_multiday_start;
    $column[$s][$n]["is_multiday_end"] = $is_multiday_end;
    $column[$s][$n]["status"] = $row['status'];
    $column[$s][$n]["color"] = $row['type'];
    $column[$s][$n]["start_time"] = hour_min($start_s);
    $column[$s][$n]["slots"] = NULL;  // to avoid undefined index NOTICE errors
    // if it's a multiple booking also fill in the name and description
    if ($n > 0)
    {
      $column[$s][$n]["data"] = $row['name'];
      $column[$s][$n]["long_descr"] = $row['entry_description'];
      $column[$s][$n]["create_by"] = $row['entry_create_by'];
      $column[$s][$n]["room_id"] = $row['room_id'];
    }
    // otherwise just leave them blank (we'll fill in the first whole slot later)
    // use NULL rather than '' just in case the value really is ''
    else
    {
      $column[$s][$n]["data"] = NULL;
      $column[$s][$n]["long_descr"] = NULL;
      $column[$s][$n]["create_by"] = NULL;
      $column[$s][$n]["room_id"] = NULL;
    }
  } // end for
  
  
  // Show the name of the booker, the description and the number of complete
  // slots in the first complete slot that the booking happens in, or at the 
  // start of the day if it started before today.

  // Find the number of time slots that the booking occupies, and the index
  // of the first slot that this booking has entirely to itself
  // We need to adjust the start and end times for DST transitions as the display
  // ignores DST
  $n_slots = intval((($end_t - $start_t) - cross_dst($start_t, $end_t))/$resolution) + 1;
  $first_slot = $start_s;
  
  // If the last time slot is already occupied, we have a multiple
  // booking in the last slot, so decrement the number of slots that
  // we will display for this booking
  if (isset($column[$end_s][1]["id"]))
  {
    $n_slots--;
    // If we're only the second booking to land on this time slot
    // then we'll have to adjust the information held for the first booking
    // (unless it's just one slot long in the first place, when it 
    // doesn't matter as it will now be part of a multiple booking).
    // If we are the third booking or more, then it will have already
    // been adjusted.
    if (!isset($column[$end_s][2]["id"]))
    {
      if ($column[$end_s][0]["slots"] > 1)
      {
        // Move the name and description into the new first slot and decrement the number of slots
        $column[$end_s + $resolution][0]["data"]       = $column[$end_s][0]["data"];
        $column[$end_s + $resolution][0]["long_descr"] = $column[$end_s][0]["long_descr"];
        $column[$end_s + $resolution][0]["create_by"]  = $column[$end_s][0]["create_by"];
        $column[$end_s + $resolution][0]["room_id"]    = $column[$end_s][0]["room_id"];
        $column[$end_s + $resolution][0]["slots"]      = $column[$end_s][0]["slots"] - 1;
      }
    }
  }
  
  // and if the first time slot is already occupied, decrement
  // again, adjust the first slot for this booking
  if (isset($column[$start_s][1]["id"]))
  {
    $n_slots--;
    $first_slot += $resolution;
    // If we're only the second booking to land on this time slot
    // then we'll have to adjust the information held for the first booking
    if (!isset($column[$start_s][2]["id"]))
    {
      // Find the first slot ($s) of the first booking
      $first_booking_id = $column[$start_s][0]["id"];
      $r = $start_s;
      // If you've got to the first slot of the day then that must be the
      // first slot of the first booking
      while ($r > $am7)
      {
        // Otherwise, step back one slot.
        $r -= $resolution;
        // If that slot contains the first booking, then step back again
        if (isset($column[$r]))
        {
          foreach ($column[$r] as $booking)
          {
            if ($booking["id"] == $first_booking_id)
            {
              continue 2;  // next iteration of the while loop
            }
          }
        }
        // If not, then we've stepped back one slot past the start of
        // the first booking, so step forward again and finish
        $r += $resolution;
        break;
      } // end while
      
      // Now we've found the time ($r) of the first slot of the first booking
      // we need to find its index ($i)
      foreach ($column[$r] as $i => $booking)
      {
        if ($booking["id"] == $first_booking_id)
        {
          break;
        }
      }

      // Finally decrement the slot count for the first booking
      // no need to worry about count going < 1: the multiple booking display
      // does not use the slot count.
      $column[$r][$i]["slots"]--;
      // and put the name and description in the multiply booked slot
      $column[$start_s][0]["data"]       = $column[$r][$i]["data"];
      $column[$start_s][0]["long_descr"] = $column[$r][$i]["long_descr"];
      $column[$start_s][0]["create_by"]  = $column[$r][$i]["create_by"];
      $column[$start_s][0]["room_id"]    = $column[$r][$i]["room_id"];
    }
  }
 
  // now we've got all the information we can enter it in the first complete
  // slot for the booking (provided it's not a multiple booking slot)
  if (!isset($column[$first_slot][1]["id"]))
  {
    $column[$first_slot][0]["data"]       = $row['name'];
    $column[$first_slot][0]["long_descr"] = $row['entry_description'];
    $column[$first_slot][0]["create_by"]  = $row['entry_create_by']; 
    $column[$first_slot][0]["room_id"]    = $row['room_id']; 
    $column[$first_slot][0]["slots"]      = $n_slots;
  }

} // end function map_add_booking()



function cell_html($cell, $query_strings, $is_invalid = FALSE, $ajaxuser = NULL)
{
  // draws a single cell in the main table of the day and week views
  //
  // $cell is a two dimensional array that is part of the map of the whole
  // display and looks like this:
  // 
  // $cell[n][id]
  //         [is_repeat]
  //         [is_multiday_start]
  //         [is_multiday_end]
  //         [color]
  //         [data]
  //         [long_descr]
  //         [create_by]
  //         [room_id]
  //         [start_time]
  //         [slots]
  //         [status]
  //
  // where n is the number of the booking in the cell.    There can be none, one or many 
  // bookings in a cell.    If there are no bookings then a blank cell is drawn with a link
  // to the edit entry form.     If there is one booking, then the booking is shown in that
  // cell.    If there is more than one booking then all the bookings are shown, but they can 
  // be shown in two different ways: minimised and maximised.   By default they are shown
  // minimised, so that the standard row height is preserved.   By clicking a control
  // the cell can be maximised.   (Multiple bookings can arise in a cell if the resolution
  // of an existing database in increased or the booking day is shifted).
  
  // $query_strings is an array containg the query strings (or partial query strings) to be
  // appended to the link used for the cell.    It is indexed as follows:
  //    ['new_periods']   the string to be used for an empty cell if using periods
  //    ['new_times']     the string to be used for an empty cell if using times
  //    ['booking']       the string to be used for a full cell
  //
  // $is_invalid specifies whether the slot actually exists or is one of the non-existent
  // slots in the transition to DST
  global $main_cell_height, $main_table_cell_border_width;
  global $area, $year, $month, $timetohighlight;
  global $enable_periods, $times_along_top, $show_plus_link;
  global $approval_enabled, $confirmation_enabled;

  global $is_kiosk, $default_bookings_open, $latecancel;
  //KTH
  //echo "cell_html is_invalid " . $is_invalid . "<br>";
  if ($ajaxuser != NULL) {
	$user = $ajaxuser;
  } else {
	  $user = getUserName();
  }
  $is_admin = (authGetUserLevel($user) >= 2);
  
  $html = '';
  
  // if the time slot has got multiple bookings, then draw a mini-table
  if(isset($cell[1]["id"]))
  {
    // Find out how many bookings there are (needed to calculate heights)
    $n_bookings = 0;
    while (isset($cell[$n_bookings]["id"]))
    {
      $n_bookings++;
    }
    
    // Make the class maximized by default so that if you don't have JavaScript then
    // you can still see all the bookings.    If you have JavaScript it will overwrite
    // the class and make it minimized.
    $html .= "<td class=\"multiple_booking maximized\">\n";
    
    // First draw the mini table
    $html .= "<div class=\"celldiv slots1 mini\">\n";
    $html .= "<div class=\"multiple_control\">+</div>\n";
    $html .= "<table>\n";
    $html .= "<tbody>\n";
    
    $row_height = $main_cell_height - (($n_bookings-1) * $main_table_cell_border_width);   // subtract the borders (first row has no top border)
    $row_height = $row_height/$n_bookings;  // split what's left between the bookings
    $row_height = (int) ceil($row_height);  // round up, so that (a) there's no empty space at the bottom
                                            // and (b) each stripe is at least 1 unit high
    for ($n=0; $n<$n_bookings; $n++)
    {
      $id          = $cell[$n]["id"];
      $is_repeat   = $cell[$n]["is_repeat"];
      $is_multiday_start = $cell[$n]["is_multiday_start"];
      $is_multiday_end   = $cell[$n]["is_multiday_end"];
      $status      = $cell[$n]["status"];
      $color       = $cell[$n]["color"];
      $descr       = htmlspecialchars($cell[$n]["data"]);
      $long_descr  = htmlspecialchars($cell[$n]["long_descr"]);
      $class = $color;
      if ($status & STATUS_PRIVATE)
      {
        $class .= " private";
      }
      if ($approval_enabled && ($status & STATUS_AWAITING_APPROVAL))
      {
        $class .= " awaiting_approval";
      }
      if ($confirmation_enabled && ($status & STATUS_TENTATIVE))
      {
        $class .= " tentative";
      }
      if ($is_multiday_start)
      {
        $class .= " multiday_start";
      }
      if ($is_multiday_end)
      {
        $class .= " multiday_end";
      }

      $html .= "<tr>\n";
      $html .= "<td class=\"$class\"" .
               (($n==0) ? " style=\"border-top-width: 0\"" : "") .   // no border for first row
               ">\n";
      $html .= "<div style=\"overflow: hidden; " .
               "height: " . $row_height . "px; " .
               "max-height: " . $row_height . "px; " .
               "min-height: " . $row_height . "px\">\n";
      $html .= "&nbsp;\n";
      $html .= "</div>\n";
      $html .= "</td>\n";
      $html .= "</tr>\n";
    }
    $html .= "</tbody>\n";
    $html .= "</table>\n";
    $html .= "</div>\n";
    
    // Now draw the maxi table
    $html .= "<div class=\"maxi\">\n";
    $total_height = $n_bookings * $main_cell_height;
    $total_height += ($n_bookings - 1) * $main_table_cell_border_width;  // (first row has no top border)
    $html .= "<div class=\"multiple_control\" " .
             "style =\"height: " . $total_height . "px; " .
                      "min-height: " . $total_height . "px; " .
                      "max-height: " . $total_height . "px; " .
             "\">-</div>\n";  
    $html .= "<table>\n";
    $html .= "<tbody>\n";
    for ($n=0; $n<$n_bookings; $n++)
    {
      $id          = $cell[$n]["id"];
      $is_repeat   = $cell[$n]["is_repeat"];
      $is_multiday_start = $cell[$n]["is_multiday_start"];
      $is_multiday_end   = $cell[$n]["is_multiday_end"];
      $status      = $cell[$n]["status"];
      $color       = $cell[$n]["color"];
      $descr       = htmlspecialchars($cell[$n]["start_time"] . " " . $cell[$n]["data"]);
      $long_descr  = htmlspecialchars($cell[$n]["long_descr"]);
      $class = $color;
      if ($status & STATUS_PRIVATE)
      {
        $class .= " private";
      }
      if ($approval_enabled && ($status & STATUS_AWAITING_APPROVAL))
      {
        $class .= " awaiting_approval";
      }
      if ($confirmation_enabled && ($status & STATUS_TENTATIVE))
      {
        $class .= " tentative";
      }
      if ($is_multiday_start)
      {
        $class .= " multiday_start";
      }
      if ($is_multiday_end)
      {
        $class .= " multiday_end";
      }
      $html .= "<tr>\n";
      $html .= "<td class=\"$class\"" .
               (($n==0) ? " style=\"border-top-width: 0\"" : "") .   // no border for first row
               ">\n";
      $html .= "<div class=\"celldiv slots1\">\n";     // we want clipping of overflow
      $html .= "<a href=\"view_entry.php?id=$id&amp;". $query_strings['booking'] . "\" title=\"$long_descr\">";
      $html .= ($is_repeat) ? "<img class=\"repeat_symbol\" src=\"images/repeat.png\" alt=\"" . get_vocab("series") . "\" title=\"" . get_vocab("series") . "\" width=\"10\" height=\"10\">" : '';
      $html .= "$descr</a>\n";
      $html .= "</div>\n";
     
      $html .= "</td>\n";
      $html .= "</tr>\n";
    }
    $html .= "</tbody>\n";
    $html .= "</table>\n";
    $html .= "</div>\n";
    
    $html .= "</td>\n";
  }  // end of if isset ( ...[1]..)
  
  // otherwise draw a cell, showing either the booking or a blank cell
  
  else
  {  
    //KTH 
    //if($is_invalid) {} else {echo "VALID";};
    if(isset($cell[0]["id"]))
    {  
      //print_r ($cell);     
      $id         = $cell[0]["id"];
      $is_repeat  = $cell[0]["is_repeat"];
      $is_multiday_start = $cell[0]["is_multiday_start"];
      $is_multiday_end   = $cell[0]["is_multiday_end"];
      $status     = $cell[0]["status"];
      $color      = $cell[0]["color"];
      $descr      = isset($cell[0]["data"]) ? htmlspecialchars($cell[0]["data"]) : NULL;
      $long_descr = htmlspecialchars($cell[0]["long_descr"]);
      $slots      = $cell[0]["slots"];
    }
    else  // id not set
    {
      unset($id);
      $slots = 1;
    }

    // $c is the colour of the cell that the browser sees. Zebra stripes normally,
    // row_highlight if we're highlighting that line and the appropriate colour if
    // it is booked (determined by the type).
    // We tell if its booked by $id having something in it
    //KTH admin ska alltid kunna klicka på en tid(inte bli invalid)
    //191003 flyttat villkor till skapandet av länk
    if ($is_admin){
      //$is_invalid = FALSE;
    }
    if (isset($id))
    {
      //KTH
      if ($is_invalid==TRUE && $is_admin == FALSE){
        if ($color == "C") { //stängd adminbokning
          $c = "C invalid"; //visa som grå
        } else {
          //191003
          if ($color == "B") {
            $c = "B invalid";
          } else {
            if ($color == "S") {
              $c = "S invalid";
            } else {
              $c = "D invalid"; //Stängd pga att tiden gått ut men gammal bokning finns, visa som röd
            }
          }
        }
      } else {
        //191003 B ska alltid vara writable
        if ($color == "B") { 
          $c .= "B writable bookable";
        } else {
          $c = $color;
        }
      }
      // 0 = confirmed
      if ($status == 0)
      {
        $c .= " confirmed";
      }

      if ($status & STATUS_PRIVATE)
      {
        $c .= " private";
      }
      if ($approval_enabled && ($status & STATUS_AWAITING_APPROVAL))
      {
        $c .= " awaiting_approval";
      }
      if ($confirmation_enabled && ($status & STATUS_TENTATIVE))
      {
        $c .= " tentative";
        //KTH
        $confirminterval = 0;
        //sätt som confirmable om tiden just nu är inom intervallet (15 min före o efter bokningens starttid)
        $confirmable = checkifconfirmable($id);
        if ( $confirmable == TRUE ) {
          $confirminterval = 1;
          $c .= " tentativeconfirmable";
        }
        //Slut KTH
      }
      if ($is_multiday_start)
      {
        $c .= " multiday_start";
      }
      if ($is_multiday_end)
      {
        $c .= " multiday_end";
      }
      // Add a class to bookings that this user is allowed to edit so that the
      // JavaScript can turn them into resizable bookings
      if (getWritable($cell[0]['create_by'], $user, $cell[0]['room_id']))
      { 
        $c .= " writable";
        if ($is_repeat)
        {
          $c .= " series";
        }
      }
    }
    else
    {
      //200311
      //TODO Visa obokad men tillgänglig slot som annan färg för admins när $default_bookings_open = FALSE...
      if (!$default_bookings_open && $is_admin && !$is_invalid) {
        $c = "unset";
      } else {
        $c = ($is_invalid) ? "invalid" : "new";
      }
    }
      
    // Don't put in a <td> cell if the slot is booked and there's no description.
    // This would mean that it's the second or subsequent slot of a booking and so the
    // <td> for the first slot would have had a rowspan that extended the cell down for
    // the number of slots of the booking.

    if (!isset($id) || isset($descr))
    {
      $html .= tdcell($c, $slots);
    

      // If the room isn't booked then allow it to be booked
      if (!isset($id))
      {
        // Don't provide a link if the slot doesn't really exist
        //191003 skapa länk även för invalid om admin
        if (!$is_invalid || $is_admin)
        {
          $html .= "<div class=\"celldiv slots1\">\n";  // a bookable slot is only one unit high
          $slot_query = ($enable_periods) ? $query_strings['new_periods'] : $query_strings['new_times'];
          // KTH tillgänglighet: länken saknar text, så rum och tid anges som etikett ("Boka rum 4, torsdag 05 november 09:00")
          $html .= "<a href=\"edit_entry.php?" . $slot_query . "\" aria-label=\"" . htmlspecialchars(slot_link_label($slot_query)) . "\">\n"; //KTH
          if ($show_plus_link)
          {
            $html .= "<img src=\"images/new.gif\" alt=\"New\" width=\"10\" height=\"10\">\n";
          }
          $html .= "</a>\n";
          $html .= "</div>\n";
        } else {//KTH 
          $html .= "<div class=\"celldiv slots1\"></div>\n";
        } 
      }
      else  // if it is booked then show the booking
      {
        $html .= "<div data-id=\"$id\" class=\"celldiv slots" .
                (($times_along_top) ? "1" : $slots) .
                "\">\n";
    
        //Visa inte namnet på den som bokat
        //för bokningar som är default type "I"
        //Visa för admin och bokaren och för specialbokningar "S"
        //Visa inte någon text för otillgängliga "B"-tider för användare
        $bookingdesc = "";
        $longbookingdesc = "";
        if ((getWritable($cell[0]['create_by'], $user, $cell[0]['room_id']) /*&& $is_invalid==FALSE*/) 
            || $is_admin || $color == "S") {
              $bookingdesc = $descr;
              $longbookingdesc = $long_descr;
        } else {
          if ($color != "B"){ 
            if ($status == 0) {
              $bookingdesc = get_vocab("booked_entry_text") ."\n";
            } else {
              $bookingdesc = get_vocab("booked_entry_text_tentative") ."\n";
            }
          } else {
            if($color == "B" && $is_invalid==TRUE && !$is_admin) {
              $bookingdesc = get_vocab("bookable_entry_text_not_available");
            } else {
              $bookingdesc = get_vocab("bookable_entry_text") ."\n";
            }
          }
          $longbookingdesc = $bookingdesc;
        }
        //KTH Visa länk till edit_entry om bokningen är valid och om användaren är behörig 
        //eller om användaren är admin
        //eller om det är en kioskdator
        //191003 Visa även länk på alla B (bookable)
        //Visa länk för den som bokat tiden om latecancel=TRUE
        
        if ((getWritable($cell[0]['create_by'], $user, $cell[0]['room_id']) && $is_invalid==FALSE)
            || (getWritable($cell[0]['create_by'], $user, $cell[0]['room_id']) && $latecancel==TRUE) 
            || ($color == "B" && $is_invalid==FALSE) 
            || $is_admin 
            || $is_kiosk && $is_invalid==FALSE) {
          $html .= "<a href=\"edit_entry.php?id=$id&amp;". $query_strings['booking'] . "\" title=\"$longbookingdesc\">";
          //$html .= "<img class=\"\" src=\"images/edit.png\" width=\"10\" height=\"10\"></br>";
          $html .= ($is_repeat) ? "<img class=\"repeat_symbol $c\" src=\"images/repeat.png\" alt=\"" . get_vocab("series") . "\" title=\"" . get_vocab("series") . "\" width=\"10\" height=\"10\">" : '';
          $html .= "$bookingdesc</a>\n";
        } else {
          //visa text om det inte är en "stängtbokning"
          if ($color != "C") { 
            $html .= ($is_repeat) ? "<img class=\"repeat_symbol $c\" src=\"images/repeat.png\" alt=\"" . get_vocab("series") . "\" title=\"" . get_vocab("series") . "\" width=\"10\" height=\"10\">" : '';
            $html .= "$bookingdesc\n";
          } else {
            $html .= "\n";
          }
        }
        $html .= "</div>\n";
      }
      $html .= "</td>\n";
    }
  }
  return $html;
}  // end function draw_cell


// Draw a time cell to be used in the first and last columns of the day and week views
//    $s                 the number of seconds since the start of the day (nominal - not adjusted for DST)
//    $url               the url to form the basis of the link in the time cell
// KTH tillgänglighet: text för länken på en ledig tid, t.ex. "Boka rum 4, torsdag 05 november 09:00".
// $query_string är samma sträng som används i länken (area=..&room=..&hour=..&minute=..&year=..&month=..&day=.. eller period=..).
function slot_link_label($query_string)
{
  global $enable_periods, $strftime_format, $mrbslang, $tbl_room;
  static $rooms = array();

  parse_str(html_entity_decode($query_string), $q);
  $room_id = isset($q['room']) ? (int) $q['room'] : 0;
  if (!isset($rooms[$room_id]))
  {
    $res = sql_query("SELECT room_number, room_name, room_name_english FROM $tbl_room WHERE id=$room_id");
    $row = ($res !== FALSE) ? sql_row_keyed($res, 0) : FALSE;
    $name = '';
    if (is_array($row))
    {
      $name = ($row['room_number'] != '') ? $row['room_number']
            : ((isset($mrbslang) && $mrbslang == 'en' && $row['room_name_english'] != '') ? $row['room_name_english'] : $row['room_name']);
    }
    // Rumsnamn kan innehålla HTML (t.ex. flaggbilder): bara ren text i aria-label
    $rooms[$room_id] = trim(html_entity_decode(strip_tags($name), ENT_QUOTES, 'UTF-8'));
  }

  $when = '';
  if (isset($q['year']) && isset($q['month']) && isset($q['day']))
  {
    $when = utf8_strftime('%A %d %B', mktime(12, 0, 0, (int) $q['month'], (int) $q['day'], (int) $q['year']));
  }
  if ($enable_periods && isset($q['period']))
  {
    $periods = array();
    $area_id = isset($q['area']) ? (int) $q['area'] : 0;
    get_periods($area_id, $periods);
    $time = isset($periods[(int) $q['period']]) ? $periods[(int) $q['period']] : '';
  }
  elseif (isset($q['hour']) && isset($q['minute']))
  {
    $time = sprintf('%02d:%02d', ((int) $q['hour']) % 24, (int) $q['minute']);
  }
  else
  {
    $time = '';
  }
  return get_vocab('a11y_book_slot', $rooms[$room_id], trim($when . ' ' . $time));
}

function time_cell_html($s, $url)
{
  global $enable_periods, $periods;
  
  $html = '';
  
  $html .= tdcell("row_labels", 1, array('name' => 'seconds', 'value' => $s));
  $html .= "<div class=\"celldiv slots1\">\n";
  if ( $enable_periods )
  {
    
    $html .= "<a href=\"$url\"  title=\""
             . get_vocab("highlight_line") . "\">"
             . period_name($s) . "</a>\n";
  }
  else
  {
    $html .= "<a href=\"$url\" title=\""
             . get_vocab("highlight_line") . "\">"
             . hour_min($s) . "</a>\n";
  }
  $html .= "</div></td>\n";
  
  return $html;
}

// Draw a room cell to be used in the first and last columns of the day view
//    $row     contains the room details; comes from an SQL query
//    $link    the href to be used for the link
function room_cell_html($row, $link)
{
  $html = '';
  $html .= tdcell("row_labels", 1, array('name' => 'room', 'value' => $row['id']));
  $html .= "<div class=\"celldiv slots1\">\n";
  $html .= "<a href=\"$link\" title=\"" . get_vocab("viewweek") . " &#10;&#10;" . $row['description'] . "\">";
  if ($row['room_number']!="" && $showroomnumber) {
	$html .= $row['room_number'] . ". " . $row['room_name'] . " " . ($row['capacity'] > 0 ? $row['capacity']."<div class=\"personicon\"></div>" : "") . ($row['capacity'] > 0 ? $row['capacity']."<div class=\"personicon\"></div>" : ""); //KTH
  } else {
	//$html .= $row['room_name'] . " " . ($row['capacity'] > 0 ? $row['capacity']."<div class=\"ui-icon ui-icon-person\" style=\"display: inline-block;top: 2px;position: relative;\"></div>" : ""); //KTH
  }
  $html .= "</a>\n";
  $html .= "</div></td>\n";
  return $html;
}

// Draw a day cell to be used in the first and last columns of the week view
//    $text     contains the date, formatted as a string
//    $link     the href to be used for the link
//    $date     the date in yyyy-mm-dd format
function day_cell_html($text, $link, $date)
{
  $html = '';
  $html .= tdcell("row_labels", 1, array('name' => 'date', 'value' => $date));
  $html .= "<div class=\"celldiv slots1\">\n";
  $html .= "<a href=\"$link\" title=\"" . get_vocab("viewday") . "\">$text</a>\n";
  $html .= "</div></td>\n";
  return $html;
}


// Output a start table cell tag <td> with color class.
// $colclass is an entry type (A-J), zebra stripes if
// empty or row_highlight if highlighted.
// $slots is the number of time slots high that the cell should be
//
// $data is an optional third parameter which if set passes the data name and value
// for use in the data- attribute.  It is an associative array with two elements,
// data['name'] and data['value'].
function tdcell($colclass, $slots)
{
  global $times_along_top;
  
  $html = '';
  if (func_num_args() > 2)
  {
    $data = func_get_arg(2);
  }
  
  $html .= "<td class=\"$colclass\"";
  if ($slots > 1)
  // No need to output more HTML than necessary
  {
    $html .= " " . (($times_along_top) ? "colspan" : "rowspan") . "=\"$slots\"";
  }
  if (isset($data))
  {
    $html .= " data-" . $data['name'] . "=\"" . $data['value'] . "\"";
  }
  $html .= ">\n";
  
  return $html;
}


// Gets the number of time slots between the beginning and end of the booking
// day.   (This is the normal number on a non-DST transition day)
function get_n_time_slots()
{
  global $morningstarts, $morningstarts_minutes, $eveningends, $eveningends_minutes;
  global $resolution;
  
  $start_first = (($morningstarts * 60) + $morningstarts_minutes) * 60;           // seconds
  $end_last = ((($eveningends * 60) + $eveningends_minutes) * 60) + $resolution;  // seconds
  $end_last = $end_last % SECONDS_PER_DAY;
  if (day_past_midnight())
  {
    $end_last += SECONDS_PER_DAY;
  }
  $n_slots = ($end_last - $start_first)/$resolution;

  return $n_slots;
}


// $s is nominal seconds
function get_query_strings($area, $room, $month, $day, $year, $s)
{
  global $morningstarts, $morningstarts_minutes;
  
  $query_strings = array();
  
  // check to see if the time is really on the next day
  $date = getdate(mktime(0, 0, $s, $month, $day, $year));
  if (hm_before($date,
                array('hours' => $morningstarts, 'minutes' => $morningstarts_minutes)))
  {
    $date['hours'] += 24;
  }
  $hour = $date['hours'];
  $minute = $date['minutes'];
  $period = period_index($s);
  $query_strings['new_periods'] = "area=$area&amp;room=$room&amp;period=$period&amp;year=$year&amp;month=$month&amp;day=$day";
  $query_strings['new_times']   = "area=$area&amp;room=$room&amp;hour=$hour&amp;minute=$minute&amp;year=$year&amp;month=$month&amp;day=$day";
  $query_strings['booking']     = "area=$area&amp;day=$day&amp;month=$month&amp;year=$year";
 
  return $query_strings;
}

// Gets the width in % of the main data columns in the day and week views
// given the number of columns, taking into account the row label columns
// and hidden columns
function get_main_column_width($n_columns, $n_hidden=0)
{
  global $row_labels_both_sides, $first_last_width, $column_hidden_width;
  
  // Calculate the percentage width of each of the main columns.   We use number_format
  // because in some locales you would get a comma for the decimal point which
  // would break the CSS
  $column_width = 100 - $first_last_width;
  if (!empty($row_labels_both_sides))
  {
    $column_width = $column_width - $first_last_width;
  }
  // Subtract the hidden columns (unless they are all hidden)
  if ($n_hidden < $n_columns)
  {
    $column_width = $column_width - ($n_hidden * $column_hidden_width);
    $column_width = number_format($column_width/($n_columns - $n_hidden), 6);
  }
  
  return $column_width;
}


function day_table_innerhtml($day, $month, $year, $room, $area, $timetohighlight=NULL, $ajaxuser=NULL)
{
  global $tbl_entry, $tbl_room, $tbl_area;
  global $enable_periods, $periods;
  global $times_along_top, $row_labels_both_sides, $column_labels_both_ends;
  global $resolution, $morningstarts, $morningstarts_minutes, $eveningends, $eveningends_minutes;
  global $first_last_width;
  global $mrbslang, $lang;
  global $number_of_columns_mobile_view;
  global $mobilescrollarrows;

  //KTH kolla om bokningar ska tas bort (när tiden har gått ut och de inte konfirmerats)
  deletetentativebookings();
  deletebookablebookings();

  $sql = "SELECT COUNT(*)
            FROM $tbl_room R, $tbl_area A
           WHERE R.area_id=$area
             AND R.area_id = A.id
             AND R.disabled = 0
             AND A.disabled = 0";
           
  $n_rooms = sql_query1($sql);

  if ($n_rooms < 0)
  {
    trigger_error(sql_error(), E_USER_WARNING);
    fatal_error(FALSE, get_vocab("fatal_db_error"));
  }
  elseif ($n_rooms == 0)
  {
    // Add an 'empty' data flag so that the JavaScript knows whether this is a real table or not
    return "<tbody data-empty=1><tr><td><h1>".get_vocab("no_rooms_for_area")."</h1></td></tr></tbody>";
  }
  
  // form the room parameter for use in query strings.    We want to preserve room information
  // if possible when switching between views
  $room_param = (empty($room)) ? "" : "&amp;room=$room";
  
  // ensure that $morningstarts_minutes defaults to zero if not set
  if (!isset($morningstarts_minutes))
  {
    $morningstarts_minutes = 0;
  }
  
  if ($enable_periods)
  {
    $resolution = 60;
    $morningstarts = 12;
    $morningstarts_minutes = 0;
    $eveningends = 12;
    $eveningends_minutes = count($periods) - 1;
  }

  $am7 = get_start_first_slot($month, $day, $year, $room, $area);
  $pm7 = get_start_last_slot($month, $day, $year, $room, $area);
  
  // Work out whether there's a possibility that a time slot is invalid,
  // in other words whether the booking day includes a transition into DST.
  // If we know that there's a transition into DST then some of the slots are
  // going to be invalid.   Knowing whether or not there are possibly invalid slots
  // saves us bothering to do the detailed calculations of which slots are invalid.
  $is_possibly_invalid = !$enable_periods && is_possibly_invalid($am7, $pm7);
            
  // We want to build an array containing all the data we want to show
  // and then spit it out. 

  // Get all appointments for today in the area that we care about.  We
  // only get the data for enabled rooms.  (If the whole area is disabled
  // then the main table won't get displayed anyway).

  // Note: The predicate clause 'start_time <= ...' is an equivalent but simpler
  // form of the original which had 3 BETWEEN parts. It selects all entries which
  // occur on or cross the current day.
  $sql = "SELECT R.id AS room_id, start_time, end_time, name, repeat_id,
                 E.id AS entry_id, type,
                 E.description AS entry_description, status,
                 E.create_by AS entry_create_by
            FROM $tbl_entry E, $tbl_room R
           WHERE E.room_id = R.id
             AND R.area_id = $area
             AND R.disabled = 0
             AND start_time <= $pm7 AND end_time > $am7
        ORDER BY start_time";   // necessary so that multiple bookings appear in the right order

  $res = sql_query($sql);
  if (! $res)
  {
    trigger_error(sql_error(), E_USER_WARNING);
    fatal_error(FALSE, get_vocab("fatal_db_error"));
  }

  $today = array();
  
  for ($i = 0; ($row = sql_row_keyed($res, $i)); $i++)
  {
    // Each row we've got here is an appointment.
    //  row['room_id'] = Room ID
    //  row['start_time'] = start time
    //  row['end_time'] = end time
    //  row['name'] = short description
    //  row['repeat_id'] = repeat type
    //  row['entry_id'] = id of this booking
    //  row['type'] = type (internal/external)
    //  row['entry_description'] = description
    //  row['entry_create_by'] = Creator/owner of entry
    //  row['status'] = Status code of the entry
  
    map_add_booking($row, $today[$row['room_id']][$day], $am7, $pm7);
	//today skapas/modifieras i funktionen eftersom argumentet börjar med ett "&"
  }
   
  // We need to know what all the rooms are called, so we can show them all.
  // Pull the data from the db and store it. Conveniently we can print the room
  // headings and capacities at the same time

  //KTH 20180130 har rummet screen?
if($lang=="en") {
	$sql = "SELECT R.room_name_english as room_name, R.capacity, R.id, R.description, R.room_number, R.screen
				FROM $tbl_room R, $tbl_area A
			   WHERE R.area_id=$area
				 AND R.area_id = A.id
				 AND R.disabled = 0
				 AND A.disabled = 0
			   ORDER BY sort_key";

} else {
	$sql = "SELECT R.room_name, R.capacity, R.id, R.description, R.room_number, R.screen
			FROM $tbl_room R, $tbl_area A
		   WHERE R.area_id=$area
			 AND R.area_id = A.id
			 AND R.disabled = 0
			 AND A.disabled = 0
		   ORDER BY sort_key";
}

  $res = sql_query($sql);

  // It might be that there are no rooms defined for this area.
  // If there are none then show an error and don't bother doing anything
  // else
  if (! $res)
  {
    trigger_error(sql_error(), E_USER_WARNING);
    fatal_error(FALSE, get_vocab("fatal_db_error"));
  }

  $n_time_slots = get_n_time_slots();
  $morning_slot_seconds = (($morningstarts * 60) + $morningstarts_minutes) * 60;
  $evening_slot_seconds = $morning_slot_seconds + (($n_time_slots - 1) * $resolution);
  
  // TABLE HEADER
  $thead = "<thead>\n";
  $header_inner = "<tr>\n";
  
  // We can display the table in two ways
  if ($times_along_top)
  {
    // with times along the top and rooms down the side
    $first_last_html = '<th class="first_last" style="width: ' . $first_last_width . '%">' . 
                       get_vocab('room') . ":</th>\n";
    $header_inner .= $first_last_html;
    
    $column_width = get_main_column_width($n_time_slots);
    
    for ($s = $morning_slot_seconds;
         $s <= $evening_slot_seconds;
         $s += $resolution)
    {
      // Put the number of seconds since the start of the day (nominal, ignoring DST)
      // in a data attribute so that JavaScript can pick it up
      $header_inner .= "<th data-seconds=\"$s\" style=\"width: $column_width%\">";
      // We need the span so that we can apply some padding.   We can't apply it
      // to the <th> because that is used by jQuery.offset() in resizable bookings
      $header_inner .= "<span>";
      if ( $enable_periods )
      {
        $header_inner .= period_name($s);
      }
      else
      {
        $header_inner .= hour_min($s);
      }
      $header_inner .= "</span>";
      $header_inner .= "</th>\n";
    }
    
    // next: line to display times on right side
    if (!empty($row_labels_both_sides))
    {
      $header_inner .= $first_last_html;
    }
  } // end "times_along_top" view (for the header)
  
  else
  {
    // the standard view, with rooms along the top and times down the side
    $first_last_html = '<th class="first_last" style="width: ' . $first_last_width . '%"><div class="roomtableheader">'. get_vocab('room') . '</div><div class="timetableheader">' . 
                       ($enable_periods ? get_vocab('period') : get_vocab('time')) . "</div></th>\n";
    $header_inner .= $first_last_html;
  
    $column_width = get_main_column_width(sql_count($res));
    
    for ($i = 0; ($row = sql_row_keyed($res, $i)); $i++)
    {
      // Put the room_id in a data attribute so that JavaScript can pick it up
      $header_inner .= "<th data-room=\"" . $row['id'] . "\" style=\"width: $column_width%\">
                        <a href=\"week.php?year=$year&amp;month=$month&amp;day=$day&amp;area=$area&amp;room=".$row['id']."\"
                        title=\"" . get_vocab("viewweek") . " &#10;&#10;".$row['description']. " &#10;" . $row['capacity']. " " . get_vocab("seats") . "\">";
						if ($row['room_number']!="" && $showroomnumber) {
              //KTH 20180130 icon för att visa att rum har en skärm
              $header_inner .= "<div class=\"roomnumber\">" . $row['room_number'] . ".&nbsp;</div><div class=\"roomname\">" . $row['room_name'] . "</div>" . ($row['capacity'] > 0 ? " <div class=\"capacity\">" .$row['capacity']. "<div class=\"personicon\"></div></div>" : "") . ($row['screen'] > 0 ? " <div class=\"capacity\"><div class=\"screenicon\"></div></div>" : "") . "</a>" . "</th>\n"; //KTH
						} else {
							$header_inner .= "<div class=\"roomname\"> " . $row['room_name'] . "</div>" . ($row['capacity'] > 0 ? " <div class=\"capacity\">" .$row['capacity']. "<div class=\"personicon\"></div></div>" : "") . ($row['screen'] > 0 ? " <div class=\"capacity\"><div class=\"screenicon\"></div></div>" : "") . "</a>" ."</th>\n"; //KTH
						}
      $rooms[] = $row['id'];
    }
  
    // next line to display times on right side
    if (!empty($row_labels_both_sides))
    {
      $header_inner .= $first_last_html;
    }
  }  // end standard view (for the header)
  $header_inner .= "</tr>\n";
  $thead .= $header_inner;
  $thead .= "</thead>\n";
  
  // Now repeat the header in a footer if required
  $tfoot = ($column_labels_both_ends) ? "<tfoot>\n$header_inner</tfoot>\n" : '';

  // TABLE BODY LISTING BOOKINGS
  $tbody = "<tbody>\n";
  
  // This is the main bit of the display
  // We loop through time and then the rooms we just got

  // if the today is a day which includes a DST change then use
  // the day after to generate timesteps through the day as this
  // will ensure a constant time step
  
  // URL for highlighting a time. Don't use REQUEST_URI or you will get
  // the timetohighlight parameter duplicated each time you click.
  $base_url="day.php?year=$year&amp;month=$month&amp;day=$day&amp;area=$area$room_param";
  
  
   
  $row_class = "even_row";
  
  // We can display the table in two ways
  
  if ($times_along_top)
  {
    // with times along the top and rooms down the side
    for ($i = 0; ($row = sql_row_keyed($res, $i)); $i++, $row_class = ($row_class == "even_row")?"odd_row":"even_row")
    {
      $tbody .= "<tr class=\"$row_class\">\n";
      $room_id = $row['id']; 
      $room_cell_link = "week.php?year=$year&amp;month=$month&amp;day=$day&amp;area=$area&amp;room=$room_id";
      $tbody .= room_cell_html($row, $room_cell_link);
      $is_invalid = array();

	  for ($s = $morning_slot_seconds;
           $s <= $evening_slot_seconds;
           $s += $resolution)
      {
        // Work out whether this timeslot is invalid and save the result, so that we
        // don't have to repeat the calculation for every room
        if (!isset($is_invalid[$s]))
        {
          $is_invalid[$s] = $is_possibly_invalid && is_invalid_datetime(0, 0, $s, $month, $day, $year);
        }
        // set up the query strings to be used for the link in the cell
        $query_strings = get_query_strings($area, $room_id, $month, $day, $year, $s);

        // and then draw the cell
		//KTH kontrollera slotens tillgänglighet
    $slotdisabled = checkifslotenabled($area, $room_id, $month, $day, $year, $s);
		$is_invalid[$s] = $slotdisabled;
        if (!isset($today[$room_id][$day][$s]))
        {
          $today[$room_id][$day][$s] = array();  // to avoid an undefined index NOTICE error
        }
		
        $tbody .= cell_html($today[$room_id][$day][$s], $query_strings, $is_invalid[$s],$ajaxuser);
      }  // end for (looping through the times) 
      if ( FALSE != $row_labels_both_sides )
      {
        $tbody .= room_cell_html($row, $room_cell_link);
      }
      $tbody .= "</tr>\n";
    }  // end for (looping through the rooms)
  }  // end "times_along_top" view (for the body)
  
  else
  {
    // the standard view, with rooms along the top and times down the side
	
    for ($s = $morning_slot_seconds;
         $s <= $evening_slot_seconds;
         $s += $resolution,
           $row_class = ($row_class == "even_row") ? "odd_row" : "even_row")
    {
      // Show the time linked to the URL for highlighting that time
      $class = $row_class;
      if (isset($timetohighlight) && ($s == $timetohighlight))
      {
        $class .= " row_highlight";
        $url = $base_url;
      }
      else
      {
        $url = $base_url . "&amp;timetohighlight=$s";
      }
      $tbody .= "<tr class=\"$class\">\n";
      $tbody .= time_cell_html($s, $url);
      $is_invalid = $is_possibly_invalid && is_invalid_datetime(0, 0, $s, $month, $day, $year);
      // Loop through the list of rooms we have for this area
      foreach ($rooms as $key => $room_id)
      {
        // set up the query strings to be used for the link in the cell
        $query_strings = get_query_strings($area, $room_id, $month, $day, $year, $s);
        
        // and then draw the cell
        //KTH kontrollera slotens tillgänglighet
        $slotdisabled = checkifslotenabled($area, $room_id, $month, $day, $year, $s);
        $is_invalid = $slotdisabled;
        if (!isset($today[$room_id][$day][$s]))
        {
          $today[$room_id][$day][$s] = array();  // to avoid an undefined index NOTICE error
        }
        //echo "day_table_innerhtml is_invalid=" . $is_invalid . "<br>";
        $tbody .= cell_html($today[$room_id][$day][$s], $query_strings, $is_invalid,$ajaxuser);
      }
      
      // next lines to display times on right side
      if ( FALSE != $row_labels_both_sides )
      {
        $tbody .= time_cell_html($s, $url);
      }
      $tbody .= "</tr>\n";
      reset($rooms);
    }
  }  // end standard view (for the body)
  
  $tbody .= "</tbody>\n";
  
  return $thead . $tfoot . $tbody;
}


function week_table_innerhtml($day, $month, $year, $room, $area, $timetohighlight=NULL, $ajaxuser=NULL)
{
  global $tbl_entry, $tbl_room, $tbl_area;
  global $enable_periods, $periods;
  global $times_along_top, $row_labels_both_sides, $column_labels_both_ends;
  global $resolution, $morningstarts, $morningstarts_minutes, $eveningends, $eveningends_minutes;
  global $weekstarts, $strftime_format;
  global $first_last_width, $column_hidden_width, $hidden_days;

  //KTH kolla om bokningar ska tas bort
  deletetentativebookings();
  //ta bort "B" bokningar om sluttiden passerats
  deletebookablebookings();
  // Check that we've got a valid, enabled room
  $sql = "SELECT COUNT(*)
            FROM $tbl_room R, $tbl_area A
           WHERE R.id=$room
             AND R.area_id=A.id
             AND R.disabled=0
             AND A.disabled = 0";
  
  $n_rooms = sql_query1($sql);
  if (($n_rooms < 0) || ($n_rooms > 1))
  {
    if ($n_rooms < 0)
    {
      // SQL error, probably because the tables haven't been created
      trigger_error(sql_error(), E_USER_WARNING);
    }
    else
    {
      // Should never happen
      trigger_error("Internal error: multiple rooms with same id", E_USER_WARNING);
    }
    fatal_error(FALSE, get_vocab("fatal_db_error"));
  }
  if ($n_rooms == 0)
  {
    // No rooms have been created yet, or else they are all disabled
    // Add an 'empty' data flag so that the JavaScript knows whether this is a real table or not
    return "<tbody data-empty=1><tr><td><h1>".get_vocab("no_rooms_for_area")."</h1></td></tr></tbody>";
  }
  
  // We have a valid room
  $num_of_days=7; // days in a week

  // ensure that $morningstarts_minutes defaults to zero if not set
  if (!isset($morningstarts_minutes))
  {
    $morningstarts_minutes = 0;
  }
  
  if ($enable_periods)
  {
    $resolution = 60;
    $morningstarts = 12;
    $morningstarts_minutes = 0;
    $eveningends = 12;
    $eveningends_minutes = count($periods) - 1;
  }
  
  // Calculate how many days to skip back to get to the start of the week
  $time = mktime(12, 0, 0, $month, $day, $year);
  $skipback = day_of_MRBS_week($time);
  $day_start_week = $day - $skipback;
  // We will use $day for links and $day_start_week for anything to do with showing the bookings,
  // because we want the booking display to start on the first day of the week (eg Sunday if $weekstarts is 0)
  // but we want to preserve the notion of the current day (or 'sticky day') when switching between pages
  
  // Define the start and end of each day of the week in a way which is not
  // affected by daylight saving...
  for ($j = 0; $j<=($num_of_days-1); $j++)
  {
    $am7[$j] = get_start_first_slot($month, $day_start_week+$j, $year, $room, $area);
    $pm7[$j] = get_start_last_slot($month, $day_start_week+$j, $year, $room, $area);
    // Work out whether there's a possibility that a time slot is invalid,
    // in other words whether the booking day includes a transition into DST.
    // If we know that there's a transition into DST then some of the slots are
    // going to be invalid.   Knowing whether or not there are possibly invalid slots
    // saves us bothering to do the detailed calculations of which slots are invalid.
    $is_possibly_invalid[$j] = !$enable_periods && is_possibly_invalid($am7[$j], $pm7[$j]);
  }
  unset($j);  // Just so that we pick up any accidental attempt to use it later

  // Get all appointments for this week in the room that we care about.
  //
  // row['room_id'] = Room ID
  // row['start_time'] = Start time
  // row['end_time'] = End time
  // row['type'] = Entry type
  // row['name'] = Entry name (brief description)
  // row['entry_id'] = Entry ID
  // row['entry_description'] = Complete description
  // row['status'] = status code
  // row['entry_create_by'] = User who created entry
  // This data will be retrieved day-by-day

  $week_map = array();

  for ($j = 0; $j<=($num_of_days-1) ; $j++)
  {
    $sql = "SELECT room_id, start_time, end_time, type, name, status, repeat_id,
                   id AS entry_id, description AS entry_description,
                   create_by AS entry_create_by
              FROM $tbl_entry
             WHERE room_id = $room
               AND start_time <= $pm7[$j] AND end_time > $am7[$j]
          ORDER BY start_time";   // necessary so that multiple bookings appear in the right order

    // Each row returned from the query is a meeting. Build an array of the
    // form:  $week_map[room][weekday][slot][x], where x = id, color, data, long_desc.
    // [slot] is based at 000 (HHMM) for midnight, but only slots within
    // the hours of interest (morningstarts : eveningends) are filled in.
    // [id], [data] and [long_desc] are only filled in when the meeting
    // should be labeled,  which is once for each meeting on each weekday.
    // Note: weekday here is relative to the $weekstarts configuration variable.
    // If 0, then weekday=0 means Sunday. If 1, weekday=0 means Monday.
  
    $res = sql_query($sql);
    if (! $res)
    {
      trigger_error(sql_error(), E_USER_WARNING);
      fatal_error(TRUE, get_vocab("fatal_db_error"));
    }
    else
    {
      for ($i = 0; ($row = sql_row_keyed($res, $i)); $i++)
      {
        map_add_booking($row, $week_map[$room][$j], $am7[$j], $pm7[$j]);
      }
    }
  }  // for ($j = 0; ...
  unset($j);  // Just so that we pick up any accidental attempt to use it later
  
  // START DISPLAYING THE MAIN TABLE
  $n_time_slots = get_n_time_slots();
  
  $morning_slot_seconds = (($morningstarts * 60) + $morningstarts_minutes) * 60;
  $evening_slot_seconds = $morning_slot_seconds + (($n_time_slots - 1) * $resolution);

  // TABLE HEADER
  $thead = "<thead>\n";
  $header_inner = "<tr>\n";

  $dformat = "%a<br>" . $strftime_format['daymonth'];
  // If we've got a table with times along the top then put everything on the same line
  // (ie replace the <br> with a space).   It looks slightly better
  if ($times_along_top)
  {
    $dformat = preg_replace("/<br>/", " ", $dformat);
  }


  // We can display the table in two ways
  if ($times_along_top)
  {
    // with times along the top and days of the week down the side
    $first_last_html = '<th class="first_last" style="width: ' . $first_last_width . '%">' . 
                       get_vocab('date') . ":</th>\n";
    $header_inner .= $first_last_html;
    
    $column_width = get_main_column_width($n_time_slots);
    
    for ($s = $morning_slot_seconds;
         $s <= $evening_slot_seconds;
         $s += $resolution)
    {
      // Put the seconds since the start of the day (nominal, not adjusted for DST)
      // into a data attribute so that it can be picked up by JavaScript
      $header_inner .= "<th data-seconds=\"$s\" style=\"width: $column_width%\">";
      // We need the span so that we can apply some padding.   We can't apply it
      // to the <th> because that is used by jQuery.offset() in resizable bookings
      $header_inner .= "<span>";
      if ( $enable_periods )
      {
        $header_inner .= period_name($s);
      }
      else
      {
        $header_inner .= hour_min($s);
      }
      $header_inner .= "</span>";
      $header_inner .= "</th>\n";
    }
    // next: line to display times on right side
    if (!empty($row_labels_both_sides))
    {
      $header_inner .= $first_last_html;
    }
  } // end "times_along_top" view (for the header)

  else
  {
    // the standard view, with days along the top and times down the side
    $first_last_html = '<th class="first_last" style="width: ' . $first_last_width . '%"><div class="daystableheader">'. get_vocab('daystableheader') . '</div><div class="timetableheader">' . 
                       ($enable_periods ? get_vocab('period') : get_vocab('time')) . "</div></th>\n";
    $header_inner .= $first_last_html;
    /*
    $first_last_html = "<th class=\"first_last\" style=\"width: " . $first_last_width . "%\">" . 
                       ($enable_periods ? get_vocab('period') : get_vocab('time')) . ":</th>";
    $header_inner .= $first_last_html;
    */
    
    $column_width = get_main_column_width($num_of_days, count($hidden_days));
    
    for ($j = 0; $j<=($num_of_days-1) ; $j++)
    {
      $t = mktime(12, 0, 0, $month, $day_start_week+$j, $year);
      $date = date('Y-n-d', $t);
    
      if (is_hidden_day(($j + $weekstarts) % 7))
      {
        // These days are to be hidden in the display (as they are hidden, just give the
        // day of the week in the header row
        $style = ($column_hidden_width == 0) ? 'display: none' : 'width: ' . $column_hidden_width . '%';
        $header_inner .= '<th class="hidden_day" style="' . $style . '">' .
                         utf8_strftime($strftime_format['dayname_cal'], $t) . 
                         "</th>\n";
      }
      else  
      {
        // Put the date into a data attribute so that it can be picked up by JavaScript
		//KTH rättat fel på quote (")
		//Gör dagens datum till annan färg
		if ($date == date('Y-n-d')) {
			$highlightclass = "class=\"today\""; //";background-color: #1954A6";
		} else {
			$highlightclass = "";
		}
        $header_inner .= "<th $highlightclass data-date=\"" . $date . "\"" 
        //191003
		. " style=\"text-align:center;width: " . $column_width . "%\"" 
		. ">" 
		. "<a href=\"day.php?year=" . mrbs_strftime("%Y", $t) 
		. "&amp;month=" 
		. mrbs_strftime("%m", $t) 
		. "&amp;day=" 
		. mrbs_strftime('%d', $t) 
		. "&amp;area=" 
		. $area 
		. "\" title=\"" 
		. get_vocab('viewday') 
		. "\">" 
		. utf8_strftime($dformat, $t) 
		. "</a></th>\n";
      }
    }  // for ($j = 0 ...
    unset($j);  // Just so that we pick up any accidental attempt to use it later
    
    // next line to display times on right side
    if (!empty($row_labels_both_sides))
    {
      $header_inner .= $first_last_html;
    }
  }  // end standard view (for the header)

  $header_inner .= "</tr>\n";
  $thead .= $header_inner;
  $thead .= "</thead>\n";

  // Now repeat the header in a footer if required
  $tfoot = ($column_labels_both_ends) ? "<tfoot>\n$header_inner</tfoot>\n" : '';

  // TABLE BODY LISTING BOOKINGS
  $tbody = "<tbody>\n";

  // URL for highlighting a time. Don't use REQUEST_URI or you will get
  // the timetohighlight parameter duplicated each time you click.
  $base_url="week.php?year=$year&amp;month=$month&amp;day=$day&amp;area=$area&amp;room=$room";
  $row_class = "even_row";

  // We can display the table in two ways
  if ($times_along_top)
  {
    // with times along the top and days of the week down the side
    // See note above: weekday==0 is day $weekstarts, not necessarily Sunday.
    for ($thisday = 0; $thisday<=($num_of_days-1) ; $thisday++, $row_class = ($row_class == "even_row")?"odd_row":"even_row")
    {
      if (is_hidden_day(($thisday + $weekstarts) % 7))
      {
        // These days are to be hidden in the display: don't display a row
        // Toggle the row class back to keep it in sequence
        $row_class = ($row_class == "even_row")?"odd_row":"even_row";
        continue;
      }
    
      else
      {
        $tbody .= "<tr class=\"$row_class\">\n";
      
        $wt = mktime( 12, 0, 0, $month, $day_start_week+$thisday, $year );
        $wday = date("d", $wt);
        $wmonth = date("m", $wt);
        $wyear = date("Y", $wt);
        $wdate = date('Y-n-d', $wt);
      
        $day_cell_text = utf8_strftime($dformat, $wt);
        $day_cell_link = "day.php?year=" . mrbs_strftime("%Y", $wt) . 
                         "&amp;month=" . mrbs_strftime("%m", $wt) . 
                         "&amp;day=" . mrbs_strftime("%d", $wt) . 
                         "&amp;area=$area";
                       
        $tbody .= day_cell_html($day_cell_text, $day_cell_link, $wdate);
        for ($s = $morning_slot_seconds;
             $s <= $evening_slot_seconds;
             $s += $resolution)
        {
          $is_invalid = $is_possibly_invalid[$thisday] && is_invalid_datetime(0, 0, $s, $wmonth, $wday, $wyear);
          // set up the query strings to be used for the link in the cell
          $query_strings = get_query_strings($area, $room, $wmonth, $wday, $wyear, $s);

          // and then draw the cell
          //KTH kontrollera slotens tillgänglighet
          $slotdisabled = checkifslotenabled($area, $room, $wmonth, $wday, $wyear, $s);
          $is_invalid = $slotdisabled;
          if (!isset($week_map[$room][$thisday][$s]))
          {
            $week_map[$room][$thisday][$s] = array();  // to avoid an undefined index NOTICE error
          }
          $tbody .= cell_html($week_map[$room][$thisday][$s], $query_strings, $is_invalid,$ajaxuser);
        }  // end looping through the time slots
        if ( FALSE != $row_labels_both_sides )
        {
          $tbody .= day_cell_html($day_cell_text, $day_cell_link, $wdate);
        }
        $tbody .= "</tr>\n";
      }
    
    }  // end looping through the days of the week
  
  } // end "times along top" view (for the body)

  else
  {
    // the standard view, with days of the week along the top and times down the side

    //antal slots för dagen
    $number_of_slots_day = ($evening_slot_seconds - $morning_slot_seconds + $resolution) / $resolution;
    for ($s = $morning_slot_seconds;
         $s <= $evening_slot_seconds;
         $s += $resolution,
           $row_class = ($row_class == "even_row") ? "odd_row" : "even_row")
    {
      // Show the time linked to the URL for highlighting that time:
      $class = $row_class;
      if (isset($timetohighlight) && ($s == $timetohighlight))
      {
        $class .= " row_highlight";
        $url = $base_url;
      }
      else
      {
        $url = $base_url . "&amp;timetohighlight=$s";
      }
      $tbody.= "<tr class=\"$class\">";
      $tbody .= time_cell_html($s, $url);
  
  
      // See note above: weekday==0 is day $weekstarts, not necessarily Sunday.
      for ($thisday = 0; $thisday<=($num_of_days-1) ; $thisday++)
      {
        if (is_hidden_day(($thisday + $weekstarts) % 7))
        {
          // These days are to be hidden in the display
          $tbody .= "<td class=\"hidden_day\">&nbsp;</td>\n";
        }
        else
        {
          // set up the query strings to be used for the link in the cell
          $wt = mktime(12, 0, 0, $month, $day_start_week+$thisday, $year);
          $wday = date("d", $wt);
          $wmonth = date("m", $wt);
          $wyear = date("Y", $wt);
          $is_invalid = $is_possibly_invalid[$thisday] && is_invalid_datetime(0, 0, $s, $wmonth, $wday, $wyear);
          $query_strings = get_query_strings($area, $room, $wmonth, $wday, $wyear, $s);
     
          // and then draw the cell
          //KTH om perioden är stängd för aktuell dag
          if (is_closed_period($area, $wmonth, $wday, $wyear)) {
            if ($s == $morning_slot_seconds) {
              $res_closed_period = get_closed_period($area, $wmonth, $wday, $wyear);
              for ($i = 0; ($row = sql_row_keyed($res_closed_period, $i)); $i++) {
                $closed_overlay = TRUE;
                $closed_overlay_text = $row['description'];
                $closed_overlay_from_date = $row['from_date'];
                $closed_overlay_to_date = $row['to_date'];
              }
              $tbody .= "<td rowspan=\"$number_of_slots_day\"><p>$closed_overlay_text</p></td>\n";
            }
          } else {
            //KTH kontrollera slotens tillgänglighet
            $slotdisabled = checkifslotenabled($area, $room, $wmonth, $wday, $wyear, $s);
            $is_invalid = $slotdisabled;
            if (!isset($week_map[$room][$thisday][$s]))
            {
              $week_map[$room][$thisday][$s] = array();  // to avoid an undefined index NOTICE error
            }
            $tbody .= cell_html($week_map[$room][$thisday][$s], $query_strings, $is_invalid,$ajaxuser);
          }
        }
  
      }    // for loop
  
      // next lines to display times on right side
      if ( FALSE != $row_labels_both_sides )
        {
          $tbody .= time_cell_html($s, $url);
        }
  
      $tbody .= "</tr>\n";
    }
  }  // end standard view (for the body)
  $tbody .= "</tbody>\n";
  
  return $thead . $tfoot . $tbody;
}
