<!-- doc-style-pdf: preset=manual toc=2 -->
<!-- doc-style-ui: h1-scale=1.80 h2-scale=1.36 h3-scale=1.12 h4-scale=1.02 h1-space=2 h2-space=10 h3-space=6 h4-space=4 h1-space-after=4 h2-space-after=4 h3-space-after=1 h4-space-after=0 -->

# X-RAAS 2.8 User Manual

<!-- NOTE: This Markdown (.md) file is the canonical source document used by X-RAAS2's built-in in-sim documentation viewer and PDF generator. -->
<!-- For standalone reading outside X-Plane, please open the formatted PDF version at Documentation/UserManual.pdf instead. -->

> [!TIP]
> You can read and search this User Manual live inside X-Plane (in 2D, Pop-Out, or VR) from **Plugins > X-RAAS > View Documentation > User Manual (In-Sim)**, by clicking **User Manual** in the X-RAAS Configuration window, or directly from the **Configuration Scopes** help card.

## 1. Introduction
X-RAAS implements a simulation of the Honeywell Runway Awareness and Advisory System (RAAS) *(Note: More specifically, the [SmartRunway and SmartLanding](https://aerospace.honeywell.com/en/products/safety-and-connectivity/smartrunway-and-smartlanding) products.)*, which is itself a set of software extensions to the Enhanced Ground Proximity Warning System (EGPWS) computer. RAAS monitors the aircraft's GPS position and other sensor inputs to construct a picture of the aircraft's position relative to runways and several other threat conditions. When a potentially hazardous condition is detected, RAAS issues caution and warning aural annunciations and visual advisories. X-RAAS models most of these annunciations.

### 1.1 Disclaimer
X-RAAS is **NOT** meant for flight training or use in real avionics. Its performance can seriously deviate from the real world system, so **DO NOT** rely on it for anything critical. It was created solely for entertainment use. This project has **no** ties to Honeywell or Laminar Research.

## 2. Installation
To install X-RAAS, simply extract the installation ZIP archive into the plugins folder. Once installed, X-RAAS will begin to function automatically. After installation, your X-Plane folder structure should look like this:

```text
[DIR]  <X-Plane Folder>
  [DIR]  Resources
    [DIR]  plugins
      [DIR]  X-RAAS2
```

On first startup of X-Plane, X-RAAS will scan all installed scenery and extract runway information to build its own data cache. Depending on the amount of scenery installed, this process can take up to 10 seconds or more. Once the cache is built, X-RAAS will use the cache and startup will be much faster. The purpose of this cache is to make sure that X-RAAS's runway information matches your scenery as closely as possible to avoid generating spurious annunciations. Once started up, X-RAAS should not impose any significant additional load on your simulator.

X-RAAS checks for updates to airport scenery or the navigational database in the simulator during startup. If scenery is added or removed, or the AIRAC cycle number is changed, X-RAAS will automatically recreate its airport data cache using the new data.

> [!NOTE]
> Updates to *existing scenery packages* might not be detected, as X-RAAS doesn't attempt to detect file modifications. If you have modified existing scenery packages and would like to force X-RAAS to refresh its airport data cache, use the menu entry "Plugins" -> "X-RAAS" -> "Recreate data cache".

### 2.1 Upgrading from X-RAAS 1.0
Version 2.0 is a complete rewrite of X-RAAS and as such, an existing X-RAAS 1.0 installation is obsolete and can be removed from the `Resources/plugins/FlyWithLua/Scripts` folder.

If you have been using customized configuration files in X-RAAS 1.0, you can carry these customization over into X-RAAS 2.0 without much difficulty. To transfer the global configuration, simply copy the `X-RAAS.cfg` file from the `Resources/plugins/FlyWithLua/Scripts` folder into the new global configuration file location in `<X-Plane>/Output/preferences`. The per-aircraft configuration file location has not changed, so there is no need to move the per-aircraft configuration files.

Please also refer to section [5.1 Graphical configuration](#51-graphical-configuration) for the new graphical configuration user interface. The GUI configuration uses the same configuration files in its backend and should thus pick up any settings made in the configuration files automatically.

## 3. Activating X-RAAS in the aircraft

### 3.1 Aircraft type requirements
X-RAAS automatically begins functioning as soon as electrical power is applied to the aircraft's primary avionics systems. Normally, RAAS is only used by airliners with a sophisticated EGPWS. RAAS advisories and performance monitoring can be a poor fit for small general aviation aircraft or aircraft with performance significantly different from airliners. To avoid producing spurious annunciations in unsuitable aircraft, X-RAAS checks during startup if the aircraft currently loaded in the simulator meets all of the following criteria:

- The aircraft *isn't* a helicopter.
- The aircraft must have at least 2 or more engines.
- The aircraft's Maximum Take Off Weight (MTOW) must be at least 5,700 kg or more.

If the aircraft is a helicopter or any of the numeric contraints above is not satisfied, X-RAAS startup is inhibited. All of these contraints are configurable, so it is possible to enable X-RAAS on any aircraft in X-Plane, provided sufficient electrical power is available. See section [5. Configuration](#5-configuration) for details on how to fine tune X-RAAS's behavior.

Please note that not all features are available on all aircraft models due to compatibility and integration considerations. Refer to section [7. Feature compatibility](#7-feature-compatibility) for a complete feature compatibility listing.

### 3.2 Annunciation mechanism and aircraft integration

#### 3.2.1 Aural annunciations
Aural annunciations are made normally through the aircraft's loudspeaker system. The following details of aural annunciations can be adjusted (refer to section [5. Configuration](#5-configuration) for details on configuring X-RAAS):

- Audio volume.
- Voice gender.
- Style of runway number pronunciation.
- Units of measure.
- Whether to append units of measure to the distance initial callout.

If the current simulator view is external, aural annunciations are suppressed.

#### 3.2.2 Visual annunciations
If visual annunciations are supported, they are performed in one of two ways:

- Overlaid in large type on the aircraft's navigation or multifunction displays in the 3D cockpit (see Figure 1 and Figure 2).
- Using a semi-translucent on-screen overlay near the top center of the screen.

Display of visual annunciations in the 3D cockpit model requires 3rd party aircraft integration. If an aircraft does not provide this integration, X-RAAS will by default fall back to display visual annunciations using the on-screen overlay. If the current simulator view is external, visual annunciations are suppressed.

Please note that not all real aircraft feature visual annunciations in their avionics. In these cases, X-RAAS will disable all visual annunciations. Refer to section [7. Feature compatibility](#7-feature-compatibility) for a list of aircraft which support visual annunciations and by what mechanism.

<!-- keep-together -->
![Example routine visual annunciation](<images/sample_ND_routine.png =80% center lightbox>)
<!-- /keep-together -->

<!-- keep-together -->
![Example non-routine and caution visual annunciations](<images/sample_ND_alert.png =80% center lightbox>)
<!-- /keep-together -->

<!-- pagebreak -->

## 4. Advisories
This section lists all the various routine, non-routine and caution advisories X-RAAS can issue for various potential hazards. It is organized by phase of flight, starting with initially approaching a runway on the ground for takeoff and progressing towards a landing and runway exit.

### 4.1 Approaching a runway on the ground
X-RAAS constructs a virtual bounding box around each runway which extends laterally approximately 1.5x the runway width from the runway centerline and 2,000 feet longitudinally from each runway threshold *(Note: If the runway has a displaced threshold, the bounding box is extended to encompass it completely, but the 2,000 ft buffer is not extended from the displaced end. Stopways are not placed in the bounding box.)*. The purpose of this 2,000 ft extension is to warn when nearing a runway's approach sector. X-RAAS will issue an advisory when the aircraft's nose is approximately 1 second from penetrating this bounding box (calculated based on ground speed). The advisory names the runway end closest to the aircraft.

<!-- keep-together -->
![Approaching a runway on the ground](<images/apch.png =80% center lightbox>)
<!-- /keep-together -->

The aural advisory is accompanied by a routine green visual advisory on the ND:

> **Visual Advisory (routine green):** `APP XX`

Where 'XX' is the runway identifier. The advisory is inhibited when ground speed exceeds 40 knots to prevent activation on takeoff and landing through intersecting runways. Please also note that the annunciation does not guarantee the ability to stop before entering the runway.

<!-- pagebreak -->

### 4.2 Lined up on runway for takeoff
<img src="images/on_rwy.png" align="right" width="280" lightbox="true" alt="Lined up on runway for takeoff" caption="Lined up on runway for takeoff" />

This annunciation is made initially on lining up on a runway (aircraft heading is within 20 degrees of runway heading). The aural advisory is accompanied by a routine green visual advisory:

> **Visual Advisory (routine green):** `ON XX`

Where 'XX' is the runway identifier. This annunciation may be supplemented by an annunciation of "FLAPS, FLAPS" if the appropriate takeoff flap configuration has not yet been selected at the time of line up. The takeoff flaps advisory is inhibited if the GPWS flaps override mode is active. If the "FLAPS, FLAPS" annunciation is to be issued, an amber non-routine 'FLAPS' visual advisory will be issued instead of the green 'ON XX' advisory:

> **Visual Advisory (amber caution):** `FLAPS`

<br clear="all"/>

### 4.3 Extended holding on a runway
If the aircraft holds in position on a runway for an extended period of time, the on-runway annunciation repeats as a non-routine advisory at configurable intervals. Holding in position is defined as the aircraft being aligned with a runway while its ground speed doesn't exceed 4 knots. The aural annunciation is repeated twice per interval (e.g. "ON RUNWAY 09 RIGHT, ON RUNWAY 09 RIGHT") and displays an amber non-routine 'ON XX' visual advisory. The default intervals are defined as follows:

- Delay until the initial annunciation: 60 seconds
- Delay until repeat annunciation: 120 seconds
- Maximum number of annunciations: 3

After the advisory has been repeated for the maximum number of times, further advisories are inhibited until the aircraft lines up on another runway. Thus, with the default configuration, the annunciations occur after holding in position for 1 minute, 3 minutes and 5 minutes. Refer to section [5. Configuration](#5-configuration) for the interval configuration parameters `on_rwy_warn_initial`, `on_rwy_warn_repeat` and `on_rwy_warn_max_n`.

<!-- pagebreak -->

### 4.4 Lined up on runway too short for takeoff
<img src="images/on_rwy_short.png" align="right" width="280" lightbox="true" alt="Lined up on runway too short for takeoff" caption="Lined up on runway too short for takeoff" />

If the runway length remaining for takeoff is below an operator-defined minimum for a safe takeoff, the "ON RUNWAY" annunciation described in subsection [4.2 Lined up on runway for takeoff](#42-lined-up-on-runway-for-takeoff) is supplemented by a runway distance remaining readout, rounded down to the nearest 100 feet or meters. The aural advisory is accompanied by a non-routine amber visual advisory on the ND:

> **Visual Advisory (amber caution):** `ON XX YY`

Where 'XX' is the runway identifier and 'YY' is the runway length remaining in hundreds of feet or meters.

<br clear="all"/>

### 4.5 Short runway takeoff
<img src="images/rwy_short_takeoff.png" align="right" width="280" lightbox="true" alt="Short runway takeoff" caption="Short runway takeoff" />

If takeoff is attempted on a runway with runway length remaining below an operator defined minimum, once ground speed exceeds 40 knots, a caution annunciation is generated: "CAUTION! SHORT RUNWAY! SHORT RUNWAY!" The aural advisory is accompanied by a caution amber visual advisory on the ND:

> **Visual Advisory (amber caution):** `SHORT RUNWAY`

<br clear="all"/>

### 4.6 Taxiway takeoff
<img src="images/twy_takeoff.png" align="right" width="280" lightbox="true" alt="Taxiway takeoff" caption="Taxiway takeoff" />

This annunciation warns of attempting takeoff on a taxiway, typically after missing a turn onto the intended departure runway. The conditions for triggering this annunciation are:

- the aircraft is NOT on a runway, and
- ground speed exceeds 40 knots.

The aural advisory is accompanied by a caution amber visual advisory on the ND:

> **Visual Advisory (amber caution):** `ON TAXIWAY`

<br clear="all"/>

<!-- pagebreak -->

### 4.7 Late rotation on takeoff
<img src="images/takeoff_roll.png" align="right" width="280" lightbox="true" alt="Late rotation on takeoff" caption="Late rotation on takeoff" />

If the aircraft is on a runway and accelerates past 40 knots ground speed, X-RAAS switches into takeoff mode. Normally most annunciations are inhibited during this mode, however, if the runway length remaining drops below an operator-defined value and rotation has not yet been initiated, X-RAAS will start to issue runway length remaining annunciations to notify the crew of the rapidly approaching runway end and the need to initiate rotation as soon as possible. No visual advisories are generated.

<br clear="all"/>

### 4.8 Rejected takeoff
In takeoff mode (on runway and ground speed greater than 40 knots), X-RAAS closely monitors the aircraft's ground speed. If the aircraft decelerates 5 knots below the maximum ground speed attained during the takeoff roll, X-RAAS assumes that the takeoff is being rejected. During a rejected takeoff, if runway length remaining decreases below 9000 feet or 2700 meters, X-RAAS will start to issue runway length remaining annunciations. No visual advisories are generated.

<!-- keep-together -->
![Rejected takeoff](<images/takeoff_rejected.png =80% center lightbox>)
<!-- /keep-together -->

<!-- pagebreak -->

### 4.9 Altimeter setting climbing through transition altitude
X-RAAS determines the transition altitude based on database information for the closest airport to the aircraft. If the aircraft climbs through the transition altitude, X-RAAS monitors the barometric altimeter subscale setting. If by 30 seconds after transitioning the subscale is not set to QNE (1013.25 hPa or 29.92 in.Hg), the following advisory is issued: "ALTIMETER SETTING". This is to prevent incorrect altitude readings in cruise, which increases the possibility of traffic collisions. The aural advisory is accompanied by a caution amber visual advisory on the ND:

> **Visual Advisory (amber caution):** `ALTM SETTING`

Please note that this advisory might not be available if transition altitude is not published in the navigation database. Flight crews must remain fully alert to crossing the transition altitude and reliance on the altimeter setting RAAS annunciation as part of standard operations is prohibited.

<!-- keep-together -->
![Altimeter setting climbing through transition altitude](<images/alt_setting_clb.png =80% center lightbox>)
<!-- /keep-together -->

<!-- pagebreak -->

### 4.10 Altimeter setting descending through transition level
This is the reverse advisory to the altimeter setting advisory during climb. X-RAAS determines the transition level based on the navigational database entries of the airport closest to the aircraft. If a fixed transition level is not published, X-RAAS calculates the lowest possible transition level based on barometric pressure readings, GPS calculated elevation AMSL and a published transition altitude, such that the calculated transition level is equal in true elevation AMSL to the transition altitude. Please note that this fallback mechanism might not be as accurate as using the ATC-assigned transition level, so reliance on this annunciation to determine the correct transition level is prohibited.

Once the aircraft descends through the transition level, X-RAAS monitors the barometric altimeter reading and GPS-calculated altitude:

- If the QNH altimeter monitor mode is enabled *(Note: See parameter `altm_qnh_mon` in section [5. Configuration](#5-configuration).)*, the GPS-determined elevation AMSL is compared to the barometric altimeter reading. If the values differ by more than a pre-determined threshold after more than 30 seconds has elapsed since crossing the transition level, an “ALTIMETER SETTING” annunciation is generated.
- If the QFE altimeter monitor mode is enabled *(Note: See parameter `altm_qfe_mon` in section [5. Configuration](#5-configuration).)*, X-RAAS compares GPS-determined elevation above the nearest aerodrome with the barometric altimeter reading to make sure that they are within a pre-determined threshold.

The default altimetry mode is QNH. The 30 second timeout for the barometric altimeter setting check can be preempted and initiated early if the aircraft descends below 1,500 feet above field elevation of the nearest airport.

The aural advisory is accompanied by a caution amber visual advisory on the ND:

> **Visual Advisory (amber caution):** `ALTM SETTING`

<!-- keep-together -->
![Altimeter setting descending through transition level](<images/alt_setting_des.png =80% center lightbox>)
<!-- /keep-together -->

### 4.11 Approaching a runway to land
To facilitate proper runway alignment, X-RAAS issues a runway approach annunciation also when approaching a runway from the air with the intention to land. The following conditions need to be met for this annunciation:

- Within approximately 3 nm of a runway.
- Track is aligned with the runway and heading is within 20 degrees of runway heading.
- In landing configuration.
- Descending through between 700 feet and 320 feet above runway threshold elevation *(Note: The annunciation is temporarily inhibited between 520-480 feet and 420-380 feet above threshold elevation to allow for GPWS or manual altitude callouts.)*.

The aural advisory is accompanied by a routine green visual advisory on the ND:

> **Visual Advisory (routine green):** `APP XX`

Where 'XX' is the runway identifier. If the runway length is below an operator-defined minimum *(Note: See parameter `min_landing_dist` in section [5. Configuration](#5-configuration).)*, the annunciation is supplemented by an additional callout of the length available for landing, rounded down to the nearest 100 feet or 100 meters. In this case, the following non-routine amber visual advisory displays on the ND instead:

> **Visual Advisory (amber caution):** `APP XX YY`

Where 'XX' is the runway identifier and 'YY' is the runway length available in hundreds of feet or meters. If the aircraft remains on approach, and descends below 400 feet, but is above 320 feet, an additional annunciation is made: "CAUTION. SHORT RUNWAY! SHORT RUNWAY!" This annunciation is accompanied by a caution amber visual advisory:

> **Visual Advisory (amber caution):** `SHORT RUNWAY`

<!-- keep-together -->
![Approaching a runway to land](<images/apch_land.png =80% center lightbox>)
<!-- /keep-together -->

### 4.12 Late flap selection during approach to land
X-RAAS also monitors the flaps configuration *(Note: See parameter `min_landing_flap` in section [5. Configuration](#5-configuration).)* during an approach to land and issues flaps advisories in case flaps are not in the proper setting for landing at certain periods during the approach, based on height above runway threshold:

- 950 feet to 600 feet, aural: "FLAPS (pause) FLAPS", visual:`FLAPS`
- 600 feet to 450 feet, aural: "FLAPS! FLAPS!", visual:`FLAPS`
- 450 feet to 300 feet, aural: "UNSTABLE! UNSTABLE!", visual:`UNSTABLE`

All visual alerts are generated at the caution level. This annunciation is inhibited if:

- the aircraft descends below 300 feet above threshold elevation, or
- the GPWS flaps override mode (or terrain override mode if the aircraft isn't equipped with a separate flaps override mode) is active, or
- gear is not down, or
- the rate of climb exceeds 300 feet per minute (go-around detection).

<!-- keep-together -->
![Late flap selection during approach to land](<images/apch_flaps.png =80% center lightbox>)
<!-- /keep-together -->

### 4.13 Steep descent late in the approach to land
To protect against steep descents late in the landing approach and "dive bombing it" at the last moment, X-RAAS calculates the aircraft glide path angle and compares it with the optimal glide path angle stored in the database for the runway. If the actual glide path angle exceeds a limiting angle, X-RAAS issues caution advisories, depending on height above runway threshold:

- 950 feet to 600 feet: aural: "TOO HIGH (pause) TOO HIGH" visual:`TOO HIGH`
- 600 feet to 450 feet: aural: "TOO HIGH! TOO HIGH!" visual:`TOO HIGH`
- 450 feet to 300 feet: aural: "UNSTABLE! UNSTABLE!" visual:`UNSTABLE`

All visual alerts are generated at the caution level. Annunciation is inhibited if:

- the aircraft descends below 300 feet above threshold elevation, or
- the GPWS terrain override mode is active, or
- the rate of climb exceeds 300 feet per minute (go-around detection).

<!-- keep-together -->
![Steep descent late in the approach to land](<images/apch_too_hig.png =80% center lightbox>)
<!-- /keep-together -->

The algorithm for calculating the limiting glide path angle is based on the aircraft's distance from the runway threshold. The distance determines a multiplier applied to the optimal angle. For example, if the multiplier is 2 and the optimal glide path angle is 3°, then the limiting angle is 6° for that particular point on the approach. Refer to Figure 15 for details on the actual multiplier values used.

<!-- keep-together -->
![Glidepath angle multiplier table](<images/gpa_mult_table.png =80% center lightbox>)
<!-- /keep-together -->

### 4.14 Excessive airspeed on approach
This check monitors airspeed during an approach and compares it with the landing speed set in the FMS. If the indicated airspeed becomes excessive while passing through pre-determined height gates above threshold elevation, X-RAAS will issue the following annunciations:

- 950 feet to 600 feet: aural: "TOO FAST (pause) TOO FAST" visual:`TOO FAST`
- 600 feet to 450 feet: aural: "TOO FAST! TOO FAST!" visual:`TOO FAST`
- 450 feet to 300 feet: aural: "UNSTABLE! UNSTABLE!" visual:`UNSTABLE`

All visual alerts are generated at the caution level. Annunciation is inhibited if:

- the aircraft descends below 300 feet above threshold elevation, or
- the GPWS terrain or flaps override mode is active, or
- the rate of climb exceeds 300 feet per minute.

<!-- keep-together -->
![Excessive airspeed on approach](<images/apch_too_fast.png =80% center lightbox>)
<!-- /keep-together -->

The amount of speed margin allowed above the landing speed depends on the height above the runway threshold and whether the landing speed includes wind and gust factors (VAPP -- common on Airbus) or not (VREF -- common on Boeing):

[width=0.8]../src/spd_table.pdf

Please note that excessive approach speed monitoring requires aircraft-specific integration. Refer to section [7. Feature compatibility](#7-feature-compatibility) for a list of aircraft which support this feature.

### 4.15 Attempting to land on a parallel taxiway
Many airports feature runways with close parallel taxiways. Under certain conditions, these can look very similar to each other during final approach and lead to confusion as to which is the runway and which is a taxiway. This increases the risk of an aircraft attempting to land on a taxiway.

To help in preventing this hazard, X-RAAS closely monitors an aircraft's position during the final stages of approach. If X-RAAS detects all of the following conditions, it will issue a caution advisory:

- Radio altitude is less than 250 feet, but more than 100 feet.
- The aircraft is in landing configuration (gear is down and flaps in the landing position).
- The aircraft is NOT in the runway approach area *or* it is NOT aligned with the runway (aircraft heading not within 20 degrees of runway heading).

The advisory is inhibited if the aircraft descends below 100 feet radio altitude *(Note: If the parallel taxiway is very close to the runway, X-RAAS may not be able to detect a taxiway landing attempt. This is due to the minimum radio altitude constraint and the runway approach area shape. There is a minimum lateral deviation value of the aircraft's longitudinal center axis from the edge of the runway surface. If the actual lateral deviation is less than this minimum value, this advisory is inhibited. For runways with a 3° glidepath, a threshold clearing height of 50 feet and roughly flat terrain in the runway approach area, the minimum lateral deviation is approximately 56 feet or 17 meters. The shallower the glidepath or the higher the terrain in the approach area, the wider the minimum lateral deviation below which this advisory will be inhibited.)*, or if the GPWS terrain override mode is active. The aural advisory is accompanied by a caution visual advisory:

> **Visual Advisory (amber caution):** `TAXIWAY`

<!-- keep-together -->
![Attempting to land on a parallel taxiway](<images/off_rwy_landing.png =80% center lightbox>)
<!-- /keep-together -->

### 4.16 Long landing/Deep landing
This annunciation protects against excessive floating on landing or an incorrectly executed too high or too fast approach, resulting in touch down very far down the runway and potentially insufficient runway length available for rollout. For this annunciation to trigger, all of the following conditions must be met:

- The aircraft is above the runway.
- Radio altitude indicates less than 100 feet, but more than 5 feet.
- Aircraft is past 1/4 of the runway length or 2,000 feet from the approach end (whichever is shorter), or remaining runway length is less than an operator-defined minimum.

<!-- keep-together -->
![Long landing](<images/long_land.png =80% center lightbox>)
<!-- /keep-together -->

X-RAAS will initially annunciate "LONG LANDING!" twice and the remaining runway length if it is less than 9,000 feet (2,700 meters) or an operator-defined maximum *(Note: See parameter `stop_dist_cutoff` in section [5. Configuration](#5-configuration).)*. Afterwards, X-RAAS will continue to annunciate runway length remaining every 1,000 feet (300 meters), unless the aircraft lands and decelerates below 40 knots ground speed, or performs a go-around (refer to section [4.18 Go-around](#418-go-around) for conditions monitored during a go-around). The aural advisory is accompanied by a caution amber visual advisory on the ND:

> **Visual Advisory (amber caution):** `LONG LANDING`

### 4.17 Landing rollout runway length remaining
During landing rollout, X-RAAS closely monitors aircraft position, ground speed and deceleration. X-RAAS will start issuing runway distance remaining annunciations in 1,000 foot or 300 meter increments if all of the following conditions are met:

- the remaining runway length is less than 5,000 feet or 1,500 meters (configurable as an operator-defined value *(Note: See parameter `stop_dist_cutoff` in section [5. Configuration](#5-configuration).)*),
- the ground speed is above 40 knots,
- the current rate of deceleration is insufficient to come to a complete stop prior to the end of the runway.

Thus the annunciation of runway length remaining during a normal landing indicates that additional braking might be required to bring the aircraft to a safe stop. The runway distance remaining annunciations are based on the position the aircraft's nosewheel will attain in approximately 1 second with an added approximate 200 foot or 60 meter buffer. Therefore a "3000 (feet) remaining" annunciation can be sounded between 3,000 to 3,200 feet remaining. The last 1,000 feet or 300 meters of runway length remaining feature two additional annunciations:

- The last 500 feet or 100 meters. Inhibited if ground speed is below 40 knots.
- The last 100 feet or 30 meters. This annunciation is sounded irrespective of ground speed as long as the aircraft remains aligned with the runway to warn the pilot of the need to perform an immediate stop or turn to avoid running off the end of the runway.

<!-- keep-together -->
![Landing rollout runway length remaining](<images/land_rollout.png =80% center lightbox>)
<!-- /keep-together -->

The runway length remaining is calculated based on the position of the threshold of the opposite runway. If the opposite runway features a displaced threshold, this displacement length is counted towards the runway length remaining, i.e. the displaced threshold portion of a runway is considered to be suitable for landing rollout. If the opposite runway features a stopway (a "blastpad"), this is NOT counted towards the runway length remaining *(Note: Stopways are normally designed for emergency use only.)*. No visual advisories are generated.

| **Distance [feet]** | **Distance [meters]** | **Maximum ground speed [knots]** |
| :--- | :--- | :--- |
| 9,000 | 2,700 | 250 |
| 8,000 | 2,400 | 250 |
| 1,000 | 300 | 250 |
| 500 | 100 | 125 |
| 100 | 30 | 60 |

### 4.18 Go-around
During go-around, runway length remaining annunciations are inhibited as soon as the aircraft climbs through 5 feet radio altitude and the following two conditions are met:

- radio altitude is below 100 feet
- rate of climb is 300 feet per minute or greater

If the rate of climb decays to below 300 feet per minute, runway length remaining annunciations are continued. If the aircraft climbs through 100 feet radio altitude, runway length remaining annunciations are not performed even if the aircraft resumes level flight.

### 4.19 Runway exit via high-speed exit taxiways
To support efficient high-traffic-density operations, landing traffic needs to be able to exit the runway environment after landing in an expeditious manner. To this end, many airports feature "high-speed exit" taxiways. These taxiways, rather than connecting to the runway at right angles, connect at relatively shallow angles, allowing landing traffic to maintain higher speed when turning off the runway. To support high-speed rollouts onto these kinds of taxiways, X-RAAS monitors groundspeed and aircraft position relative to the runway after landing. If the aircraft exceeds a limiting ground speed, this annunciation will be generated: "CAUTION! ON TAXIWAY! ON TAXIWAY!" and `ON TAXIWAY` on the ND.

- As long as the aircraft remains on a runway, no limiting ground speed is imposed.
- If the aircraft leaves the runway, but remains within the runway approach bounding box (as described in section [4.1 Approaching a runway on the ground](#41-approaching-a-runway-on-the-ground)), the limiting ground speed is 60 knots.
- If the aircraft leaves both the runway and the runway approach bounding box, the limiting ground speed is 40 knots.

<!-- keep-together -->
![Runway exit via high-speed exit taxiways](<images/taxi_offrwy.png =80% center lightbox>)
<!-- /keep-together -->

## 5. Configuration
Just like the real system, X-RAAS can be extensively customized to suit the particular operational requirements of an aircraft or airline. For this purpose, X-RAAS contains both a graphical and textual configuration interface. Both interfaces have equivalent capability. The graphical configuration system simply generates a text configuration that is then stored on disk and read by X-RAAS during startup.

### 5.1 Graphical configuration
To open the graphical configuration interface, choose **Plugins > X-RAAS > X-RAAS configuration...** from X-Plane's main menu (or bind the `xraas/toggle_config_gui` command). The window reflects the currently active configuration of X-RAAS and lets you hover any label or control for interactive help, adjust values with the mouse wheel, or scale and theme the panel using the top toolbar.

Settings are organized into three tabs -- **Global settings**, **Monitor settings**, and **Customize parameters** -- followed by the **Configuration Scope** action bar at the bottom of the window.

#### 5.1.1 Global settings

The **Global settings** tab organizes master controls into **General & Voice** (with an inset **Speech** panel grouping *Use Text-To-Speech*, *Voice gender*, and *Long vs. deep landing callout* alongside a live speaker preview button) and **Visual Alerts & Startup**. Live audio previews -- both the speaker button inside **Speech** and the **Audio volume** slider on Tab 3 -- immediately reflect your current on-screen TTS, voice gender, and volume selections without requiring you to click **Save** first.

<!-- keep-together -->
![Global settings tab](<images/config_window_1.png =88% center lightbox>)
<!-- /keep-together -->

<!-- table-preset: cols="190,325,72,225" -->
| **Setting** | **Description** | **Default** | **Config Param** |
| :--- | :--- | :--- | :--- |
| **Enabled** | Master ON/OFF switch.<br/>**ON:** X-RAAS starts up automatically if the loaded aircraft is compatible.<br/>**OFF:** X-RAAS startup is completely inhibited. | **ON** | `enabled` |
| **Call out distances in feet** | Selects the distance unit used in aural and visual annunciations.<br/>**ON:** Call out distances in feet.<br/>**OFF:** Call out distances in meters.<br/>*(Parameter fields on Tab 3 always use their labeled metric units.)* | **ON** | `use_imperial` |
| **US runway numbers** | Controls leading zeros on single-digit runway identifiers.<br/>**ON:** Pronounce without a leading zero (FAA style, e.g. `1L`).<br/>**OFF:** Pronounce with a leading zero (ICAO style, e.g. `01L`). | **OFF** | `us_runway_numbers` |
| **Speak units** | Controls whether distance units (`FEET` / `METERS`) are appended to initial runway distance callouts.<br/>**ON:** Append units on initial distance callouts.<br/>**OFF:** Omit unit names from distance callouts. | **ON** | `speak_units` |
| **Shared audio driver context** | Selects whether X-RAAS shares X-Plane's OpenAL audio context or creates its own.<br/>**ON:** Share X-Plane's OpenAL audio context (helpful on certain Windows audio drivers that disallow multiple contexts).<br/>**OFF:** Use a dedicated OpenAL audio context.<br/>*Note: sharing a context may conflict with some third-party aircraft or plugins.* | **OFF** | `openal_shared` |
| **Use Text-To-Speech** | Synthesize callouts with the host operating system's speech engine instead of X-RAAS's bundled audio clips.<br/>**ON:** Use OS text-to-speech (disables the *Voice gender* selector).<br/>**OFF:** Use bundled recorded voice clips.<br/>*Note: not available on Linux.* | **OFF** | `use_tts` |
| **Voice gender** | Switches the recorded voice set between **Male** and **Female** (click or scroll). Ignored when **Use Text-To-Speech** is enabled. | **Female** | `voice_female` |
| **Long vs. deep landing callout** | Selects the spoken phrase for late touchdowns -- **LONG LANDING** or **DEEP LANDING** -- with an inline speaker button for instant live audio preview using your current on-screen speech settings. See section [4.16 Long landing/Deep landing](#416-long-landingdeep-landing). | **LONG LANDING** | `say_deep_landing` |
| **Visual alerts** | Master toggle for visual annunciations on both the aircraft ND and the fallback on-screen overlay. See section [3.2.2 Visual annunciations](#322-visual-annunciations). | **ON** | `nd_alerts_enabled` |
| **Visual alert overlay** | Permits displaying visual alerts via the fallback on-screen overlay when native ND integration is unavailable. See section [3.2.2 Visual annunciations](#322-visual-annunciations). | **ON** | `nd_alert_overlay_enabled` |
| **Always show visual alerts using overlay** | Forces visual alerts onto the on-screen overlay even on aircraft that provide native virtual-cockpit ND integration. See section [3.2.2 Visual annunciations](#322-visual-annunciations). | **OFF** | `nd_alert_overlay_force` |
| **Silence in external views** | **ON:** Inhibit audible playback and on-screen visual overlay alerts while the camera is outside the cockpit.<br/>**OFF:** Allow alerts in external views. | **ON** | `disable_ext_view` |
| **Show in replay mode** | **ON:** Permit X-RAAS annunciations during X-Plane replay playback.<br/>**OFF:** Inhibit X-RAAS while in replay mode (recommended to avoid spurious replay callouts). | **OFF** | `override_replay` |
| **Start up in helicopters** | **ON:** Permit startup if the loaded aircraft is a helicopter (other checks such as minimum engines and MTOW still apply).<br/>**OFF:** Inhibit startup in helicopters.<br/>*Note: omitted in aircraft-embedded packages.* See section [3.1 Aircraft type requirements](#31-aircraft-type-requirements). | **OFF** | `allow_helos` |
| **Show startup notification** | Displays a brief toast notification on startup confirming X-RAAS is active and which distance units are in use (does not affect X-RAAS startup itself).<br/>*Note: omitted in aircraft-embedded packages.* | **ON** | `startup_notify` |
| **Notify when X-RAAS auto-inhibits** | Displays a brief notification when the loaded aircraft does not meet minimum requirements and X-RAAS auto-inhibits.<br/>*Note: omitted in aircraft-embedded packages.* | **ON** | `auto_disable_notify` |
| **Override electrical check** | **ON:** Allow X-RAAS to run even if aircraft electrical bus datarefs report unpowered avionics.<br/>**OFF:** Require normal aircraft electrical bus power before starting up. | **OFF** | `override_electrical` |

#### 5.1.2 Monitor settings

The **Monitor settings** tab groups all 25 individual RAAS monitors chronologically left-to-right by phase of flight: **Taxiway & Takeoff**, **Approach & Gates**, and **Altimeter & Landing**.

<!-- keep-together -->
![Monitor settings tab](<images/config_window_2.png =88% center lightbox>)
<!-- /keep-together -->

<!-- table-preset: cols="190,325,72,225" -->
| **Monitor** | **Description** | **Default** | **Config Param** |
| :--- | :--- | :--- | :--- |
| **Approaching runway on ground** | Announce when taxiing toward a runway. See section [4.1 Approaching a runway on the ground](#41-approaching-a-runway-on-the-ground). | **ON** | `apch_rwy_on_gnd_mon` |
| **On runway lined up** | Announce the runway identifier once lined up for takeoff. See section [4.2 Lined up on runway for takeoff](#42-lined-up-on-runway-for-takeoff). | **ON** | `on_rwy_lineup_mon` |
| **On short runway lined up** | Announce available runway length remaining when lining up on a short runway. See section [4.4 Lined up on runway too short for takeoff](#44-lined-up-on-runway-too-short-for-takeoff). | **ON** | `on_rwy_lineup_short_mon` |
| **On runway lined up flaps** | Issue a `FLAPS` caution if takeoff flaps are not set upon lining up. See section [4.2 Lined up on runway for takeoff](#42-lined-up-on-runway-for-takeoff). | **ON** | `on_rwy_lineup_flaps_mon` |
| **Short runway takeoff** | Issue a caution when initiating takeoff with insufficient runway remaining. See section [4.5 Short runway takeoff](#45-short-runway-takeoff). | **ON** | `on_rwy_tkoff_short_mon` |
| **On runway extended holding** | Issue periodic `ON RUNWAY` reminders during extended holding on an active runway. See section [4.3 Extended holding on a runway](#43-extended-holding-on-a-runway). | **ON** | `on_rwy_hold_mon` |
| **Taxiway takeoff** | Issue an `ON TAXIWAY` caution if accelerating to takeoff speed on a taxiway. See section [4.6 Taxiway takeoff](#46-taxiway-takeoff). | **ON** | `twy_tkoff_mon` |
| **Late rotation** | Warn if rotation has not been initiated before the remaining-runway threshold. See section [4.7 Late rotation on takeoff](#47-late-rotation-on-takeoff). | **ON** | `late_rotation_mon` |
| **Distance remaining on RTO** | Announce runway distance remaining during a rejected takeoff (`RTO`). See section [4.8 Rejected takeoff](#48-rejected-takeoff). | **ON** | `dist_rmng_rto_mon` |
| **Approaching runway in air** | Announce runway alignment on final approach. See section [4.11 Approaching a runway to land](#411-approaching-a-runway-to-land). | **ON** | `apch_rwy_in_air_mon` |
| **Approaching short runway in air** | Issue a caution when approaching a runway shorter than the minimum landing distance. See section [4.11 Approaching a runway to land](#411-approaching-a-runway-to-land). | **ON** | `apch_rwy_in_air_short_mon` |
| **Too high approach (upper gate)** | Enable the upper-gate `TOO HIGH` approach monitor (`950-600 ft AFE`). See section [4.13 Steep descent late in the approach to land](#413-steep-descent-late-in-the-approach-to-land). | **ON** | `apch_too_high_upper_mon` |
| **Too high approach (lower gate)** | Enable the lower-gate `TOO HIGH` approach monitor (`600-450 ft AFE`). See section [4.13 Steep descent late in the approach to land](#413-steep-descent-late-in-the-approach-to-land). | **ON** | `apch_too_high_lower_mon` |
| **Too fast approach (upper gate)** | Enable the upper-gate `TOO FAST` approach monitor (`950-600 ft AFE`). See section [4.14 Excessive airspeed on approach](#414-excessive-airspeed-on-approach). | **ON** | `apch_too_fast_upper_mon` |
| **Too fast approach (lower gate)** | Enable the lower-gate `TOO FAST` approach monitor (`600-450 ft AFE`). See section [4.14 Excessive airspeed on approach](#414-excessive-airspeed-on-approach). | **ON** | `apch_too_fast_lower_mon` |
| **Landing flaps (upper gate)** | Enable the upper-gate late landing-flap monitor (`950-600 ft AFE`). See section [4.12 Late flap selection during approach to land](#412-late-flap-selection-during-approach-to-land). | **ON** | `apch_flaps_upper_mon` |
| **Landing flaps (lower gate)** | Enable the lower-gate late landing-flap monitor (`600-450 ft AFE`). See section [4.12 Late flap selection during approach to land](#412-late-flap-selection-during-approach-to-land). | **ON** | `apch_flaps_lower_mon` |
| **Unstable approach** | Announce `UNSTABLE` on final approach based on the active lower-gate approach monitors. See sections [4.12](#412-late-flap-selection-during-approach-to-land), [4.13](#413-steep-descent-late-in-the-approach-to-land), and [4.14](#414-excessive-airspeed-on-approach). | **ON** | `apch_unstable_mon` |
| **QNE altimeter setting** | Monitor standard `QNE` (`1013 hPa` / `29.92 inHg`) above transition altitude. See section [4.9 Altimeter setting climbing through transition altitude](#49-altimeter-setting-climbing-through-transition-altitude). | **ON** | `altm_qne_mon` |
| **QNH altimeter setting** | Monitor local `QNH` below transition level. See section [4.10 Altimeter setting descending through transition level](#410-altimeter-setting-descending-through-transition-level). | **ON** | `altm_qnh_mon` |
| **QFE altimeter setting** | Monitor field-elevation `QFE` altimeter setting mode. See section [4.10 Altimeter setting descending through transition level](#410-altimeter-setting-descending-through-transition-level). | **OFF** | `altm_qfe_mon` |
| **Taxiway landing** | Issue a `CAUTION TAXIWAY` alert when approaching a taxiway to land. See section [4.15 Attempting to land on a parallel taxiway](#415-attempting-to-land-on-a-parallel-taxiway). | **ON** | `twy_land_mon` |
| **Long landing** | Issue a caution if touchdown occurs past the long-landing threshold. See section [4.16 Long landing/Deep landing](#416-long-landingdeep-landing). | **ON** | `long_land_mon` |
| **Distance remaining on landing** | Announce runway distance remaining during landing rollout. See section [4.17 Landing rollout runway length remaining](#417-landing-rollout-runway-length-remaining). | **ON** | `dist_rmng_land_mon` |
| **Approaching runway end** | Issue `RUNWAY END` distance-remaining advisories near the far end of the runway. | **ON** | `rwy_end_mon` |

#### 5.1.3 Customize parameters

Every control on **Customize parameters** supports mouse-wheel stepping, horizontal dragging, double-click (or `Cmd`/`Ctrl`-click) numeric entry, and an inline **reset/restore** button that toggles cleanly back to the X-RAAS factory default.

<!-- keep-together -->
![Customize parameters tab](<images/config_window_3.png =88% center lightbox>)
<!-- /keep-together -->

<!-- table-preset: cols="190,325,72,225" -->
| **Parameter** | **Description** | **Default** | **Config Param** |
| :--- | :--- | :--- | :--- |
| **Audio volume** | Relative audio gain for X-RAAS aural annunciations (`0 %` to `100 %`). Releasing or scrolling the slider plays a live *"Caution"* voice preview at the current on-screen volume and voice gender (ignored when OS Text-to-Speech is active). | **100 %** | `voice_volume` |
| **Min. engines** | Minimum number of engines required for the aircraft to be treated as an airliner and permit X-RAAS startup.<br/>*Note: omitted in aircraft-embedded packages.* | **2** | `min_engines` |
| **Min. MTOW** | Lowest aircraft Maximum Takeoff Weight (`MTOW`, in kg) required to permit X-RAAS startup.<br/>*Note: omitted in aircraft-embedded packages.* | **5700 kg** | `min_mtow` |
| **Min. takeoff dist.** | Minimum runway length remaining considered safe for takeoff; shorter runways trigger caution annunciations. See section [4.4 Lined up on runway too short for takeoff](#44-lined-up-on-runway-too-short-for-takeoff). | **1000 m** | `min_takeoff_dist` |
| **Min. landing dist.** | Minimum runway length remaining considered safe for landing; shorter runways trigger caution annunciations. See section [4.11 Approaching a runway to land](#411-approaching-a-runway-to-land). | **800 m** | `min_landing_dist` |
| **Min. rotation dist.** | Remaining runway length threshold by which, if rotation has not begun, X-RAAS starts issuing distance-remaining warnings. See section [4.7 Late rotation on takeoff](#47-late-rotation-on-takeoff). | **400 m** | `min_rotation_dist` |
| **Min. rotation angle** | Minimum pitch angle relative to runway slope above which X-RAAS considers takeoff rotation initiated. See section [4.7 Late rotation on takeoff](#47-late-rotation-on-takeoff). | **3.0 deg** | `min_rotation_angle` |
| **Runway cutoff len.** | During landing rollout, distance-remaining callouts are suppressed while remaining runway length stays above this value. See section [4.17 Landing rollout runway length remaining](#417-landing-rollout-runway-length-remaining). | **1600 m** | `stop_dist_cutoff` |
| **Hold warn (initial)** | Seconds of extended holding on an active runway before issuing the first `ON RUNWAY` reminder. See section [4.3 Extended holding on a runway](#43-extended-holding-on-a-runway). | **60 sec** | `on_rwy_warn_initial` |
| **Hold warn (repeat)** | Seconds between subsequent `ON RUNWAY` reminders during extended runway holding. See section [4.3 Extended holding on a runway](#43-extended-holding-on-a-runway). | **120 sec** | `on_rwy_warn_repeat` |
| **Hold warn maximum** | Maximum number of `ON RUNWAY` reminders issued for a single extended runway hold. See section [4.3 Extended holding on a runway](#43-extended-holding-on-a-runway). | **3** | `on_rwy_warn_max_n` |
| **GPA limit multiplier** | Maximum glidepath-angle multiplier used by the `TOO HIGH` approach monitor. See section [4.13 Steep descent late in the approach to land](#413-steep-descent-late-in-the-approach-to-land). | **2.0** | `gpa_limit_mult` |
| **GPA limit maximum** | Maximum absolute glidepath angle (in degrees) used by the `TOO HIGH` approach monitor. See section [4.13 Steep descent late in the approach to land](#413-steep-descent-late-in-the-approach-to-land). | **8.0 deg** | `gpa_limit_max` |
| **Long land abs. limit** | Maximum distance past the approach threshold before touchdown is flagged as a long/deep landing. See section [4.16 Long landing/Deep landing](#416-long-landingdeep-landing). | **610 m** | `long_land_lim_abs` |
| **Long land fraction** | Fraction of total runway length (`0.00` to `1.00`) past the threshold before touchdown is flagged as a long/deep landing. See section [4.16 Long landing/Deep landing](#416-long-landingdeep-landing). | **0.25** | `long_land_lim_fract` |
| **Min. landing flaps** | Minimum relative flap handle ratio (`0.00` up to `1.00` full) considered valid for landing.<br/>*Note: omitted in aircraft-embedded packages.* See section [4.12 Late flap selection during approach to land](#412-late-flap-selection-during-approach-to-land). | **0.50** | `min_landing_flap` |
| **Min. takeoff flaps** | Minimum relative flap handle ratio (`0.00` to `1.00`) considered valid for takeoff.<br/>*Note: omitted in aircraft-embedded packages.* See section [4.2 Lined up on runway for takeoff](#42-lined-up-on-runway-for-takeoff). | **0.10** | `min_takeoff_flap` |
| **Max. takeoff flaps** | Maximum relative flap handle ratio (`0.00` to `1.00`) considered valid for takeoff.<br/>*Note: omitted in aircraft-embedded packages.* See section [4.2 Lined up on runway for takeoff](#42-lined-up-on-runway-for-takeoff). | **0.75** | `max_takeoff_flap` |
| **Visual alert timeout** | Duration in seconds that visual alerts remain displayed on the ND or on-screen overlay. | **7 sec** | `nd_alert_timeout` |
| **Visual alert filter** | Controls which visual alert severities are shown:<br/>**ALL:** routine, non-routine, and caution alerts.<br/>**NON-R:** non-routine and caution alerts only.<br/>**CAUT:** caution alerts only. | **ALL** | `nd_alert_filter` |
| **Overlay font file** | Font file (`.ttf` / `.otf`) inside `data/fonts/` used for the visual alert overlay. Click the folder icon to browse installed fonts, or reset to `default (ShareTech)`. | *(auto)* | `nd_alert_overlay_font` |
| **Overlay font size** | Pixel size of the font rendered on the visual alert overlay. | **28 px** | `nd_alert_overlay_font_size` |

#### 5.1.4 Configuration scope buttons & utilities

The footer action bar lets you save or remove configuration overrides across X-RAAS's three precedence scopes (**Airline**, **Aircraft**, and **Global**), preview exact diffs before resetting, test visual alert toasts, or open this User Manual directly. The green **ACTIVE** pill indicates which scope is currently loaded; lower-priority scopes are locked until higher-priority overrides are reset. Clicking **Save** or **Reset** displays a scope-specific confirmation toast naming the target aircraft/scope and `.cfg` file written or removed (plus the new active fallback scope after a reset).

<!-- table-preset: cols="190,622" -->
| **Control** | **Action** |
| :--- | :--- |
| **Save Airline** | Save current settings to the active livery's configuration file (highest precedence). See section [5.3 Configuration storage and loading](#53-configuration-storage-and-loading). |
| **Save Aircraft** | Save current settings to the loaded aircraft's configuration file (applies to all liveries without an Airline override). See section [5.3 Configuration storage and loading](#53-configuration-storage-and-loading). |
| **Save Global** | Save current settings as the global fallback default for all compatible aircraft *(omitted in aircraft-embedded packages)*. See section [5.3 Configuration storage and loading](#53-configuration-storage-and-loading). |
| **Reset Airline / Aircraft / Global** | Remove the corresponding configuration file and fall back to the next lower scope (or factory defaults). |
| **`(i)` Reset Preview** | Located beside each **Reset** button -- opens an interactive diff card inspecting that `.cfg` file on disk and listing every setting that would change if you click **Reset** (without modifying any files). |
| **Test Alert Toast** | Cycle through sample Advisory, Caution, Warning, and Status toast notifications so you can preview placement and styling live. |
| **Configuration Scopes** | Open an interactive reference card summarizing the **Airline > Aircraft > Global** precedence hierarchy with a direct link to this chapter. |
| **User Manual** | Open or focus this searchable in-sim User Manual window directly from the Configuration panel. |

### 5.2 Text-based configuration
The text-based configuration file is called `X-RAAS.cfg`. A sample file is provided in the `sample-config` folder in the X-RAAS distribution package. You can open it up in any text editor such as Notepad or TextEdit. Please note, that the file must first be moved to a different folder if you want to use it (see section [5.3 Configuration storage and loading](#53-configuration-storage-and-loading)). The configuration file is simply a set of lines in the following format:

```text
<Parameter> = <Value>
```

You can set the value of a parameter any number of times in a configuration file. The last setting encountered will be the one used. Please note that if you are satisfied with the default value of a parameter, you do not need to set it in the configuration file. Absence of a parameter setting implies that X-RAAS should use the default value. This should help to keep your configuration file short.

Anything following a hash sign (#) is considered a comment and ignored by X-RAAS:

```text
# This is a comment. X-RAAS ignores what's on this line.
<Parameter> = <Value>
```

### 5.3 Configuration storage and loading
X-RAAS supports three kinds of saved configurations, depending on the configuration file name found in the X-Plane preferences folder. The files are loaded in the following order (the 1st file found is used):

- **Airline configuration:** This configuration is stored in the global X-Plane configuration folder in the file `X-RAAS_AIRCRAFT-FOLDERNAME_LIVERY-FOLDERNAME.cfg`<br/> (e.g. `Output/preferences/X-RAAS_ToLiss_A32N_AIR_France_F-GNEO.cfg`).
- **Aircraft configuration:** This configuration is stored in the global X-Plane configuration folder in the file `X-RAAS_AIRCRAFT-FOLDERNAME.cfg`<br/> (e.g. `Output/preferences/X-RAAS_ToLiss_A32N.cfg`).
- **Global configuration:** This configuration is stored in the global X-Plane configuration folder (e.g. `Output/preferences/X-RAAS.cfg`).

If no custom configuration was found, X-RAAS reverts to its hard-coded default settings. You may choose to manually edit the configuration file. If a specific configuration rule is not present in the file, a lower-priority configuration file may override it. Therefore it is possible to hand-edit only specific configuration rules in the higher priority configuration files and leave other options for lower-priority configuration files.

```text
[DIR]  <X-Plane Folder>
  [DIR]  Output
    [DIR]  preferences
      [FILE]  X-RAAS.cfg       --  overrides settings shared by all aircraft
      [FILE]  X-RAAS_AIRCRAFT-FOLDERNAME.cfg
  ^  overrides global settings only for this AIRCRAFT
      [FILE]  X-RAAS_AIRCRAFT-FOLDERNAME_LIVERY-FOLDERNAME.cfg
  ^  overrides aircraft settings only for this LIVERY
```

The sample configuration file shipped with X-RAAS contains a list of all settable parameters with comments on what they do (though all lines are commented out, so all parameters are set to their defaults). Refer to the sample configuration file for a reference on all parameters.

## 6. Electrical system integration
X-RAAS is internally connected to electrical bus #1 and #2 in the aircraft (normally the "left" and "right" electrical bus) and is also subject to the master "Avionics on" switch (if installed on the aircraft). Losing power on both electrical buses or setting the master avionics switch to the "off" position will result in X-RAAS shutting down. X-RAAS requires a minimum of at least 11 Volts to be present on one of the electrical buses to operate and nominally consumes around 40 Watts of power.

In case your aircraft model is having integration problems with X-RAAS, it is possible to disable X-RAAS's electrical checks and have it always turn on, regardless of power state on the aircraft's electrical buses. See the `override_electrical` parameter described in section [5. Configuration](#5-configuration).

<!-- pagebreak -->

## 7. Feature compatibility
The following table lists aircraft-specific feature compatibility. Features and monitors not listed in the table's columns are supported on all aircraft.

<!-- table-preset: cols="290,96,62,68,62,96" -->
| **Aircraft Model Name** | **GTO** | **GFO** | **VAND** | **VAO** | **EASM** |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Laminar Research Boeing 747-400<br/> (X-Plane 10 & X-Plane 11) | ✗ | ✗ | ✓ | ✓ | ✗ |
| Laminar Research MD-82 | ✗ | ✗ | ✓ | ✓ | ✗ |
| Laminar Research Boeing 737-800 | ✗ | ✗ | ✓ | ✓ | ✗ |
| FlightFactor Airbus A320 | ✓ | ✓ | ✗ | ✓ | ✓ |
| FlightFactor 757 v1 | ✓ | ✓ | ✗ | ✓ | ✗ |
| FlightFactor 757 v2 | ✓ | ✓ | ✓ | ✓ | ✗ |
| FlightFactor 767-300ER | ✓ | ✓ | ✓ | ✓ | ✗ |
| FlightFactor 777 | ✓ (GEAR) | ✓ | ✓ | ✓ | ✓ (REF) |
| IXEG 737-300 | ✓ (GEAR) | ✓ | ✓ | ✗ | ✗ |
| FlyJSim 732 Twinjet | ✓ (FLAP) | ✓ | ✗ | ✗ | ✗ |
| Carenado Beechcraft 1900D v1 | ✗ | ✗ | ✓ | ✓ | ✗ |
| JRollon BAe Jetstream 32 | ✗ | ✗ | ✓ | ✓ | ✗ |
| JARDesign Airbus A320 Neo | ✓ | ✓ | ✗ | ✓ | ✓ |
| JARDesign Airbus A330-243 | ✓ | ✓ | ✗ | ✓ | ✓ |
| *Other aircraft* | ✗ | ✗ | ✗ | ✓ | ✗ |

**Legend:**

- **GTO (GPWS Terrain Override):** GPWS terrain override selection is supported. Subscripts:
  - **✓:** the function is engaged using the standard GPWS terrain override switch.
  - **✓ (GEAR):** the aircraft isn't equipped with a dedicated terrain-override switch, or the switch is inoperative. The function is instead engaged using the GPWS gear override switch.
  - **✓ (FLAP):** the aircraft isn't equipped with a dedicated terrain-override switch, or the switch is inoperative. The function is instead engaged using the GPWS flaps override switch.
- **GFO (GPWS Flaps Override):** GPWS flaps override selection is supported.
- **VAND (Visual Alerts on Navigation Display):** Visual alerts will display integrated in the 3D cockpit on the navigation display.
- **VAO (Visual Alerts on Overlay):** Visual alerts will display using an on-screen overlay near the top center of the screen.
- **EASM (Excessive Approach Speed Monitor):** Monitoring of excessive approach speed is supported. Refer to section [4.14 Excessive airspeed on approach](#414-excessive-airspeed-on-approach) for details on this monitor. Subscripts:
  - **✓:** Both the VREF and VAPP methods are supported. Which method is used depends on the setting in the FMS. If a VAPP speed is set, the VAPP method will be used. Otherwise X-RAAS falls back to using the VREF method if the VREF speed is set in the FMS.
  - **✓ (REF):** Only the VREF method is supported.

<!-- pagebreak -->

## 8. About the X-RAAS project

### 8.1 Author
X-RAAS was written by Sašo Kiselkov. You can contact the author at:

[skiselkov@gmail.com](mailto:skiselkov@gmail.com)

### 8.2 Acknowledgements
The X-RAAS project would like to thank the following people for their valuable help in testing, reporting bugs, modernizing, and improving X-RAAS:

- Chris Hargreaves
- Jean Joubert
- Kyle Madore
- Pascal "[hectopascal](https://www.youtube.com/channel/UCg7RwFfTBq19oIxUkjuo_Ig)" Reichel
- Olivier Butler (`@olivierbutler`) -- X-Plane 12 maintenance & v2.3+ builds
- Steven L. Goldberg (`@slgoldberg`) -- X-Plane 12 Panel Graphics migration (`ImgWindow v2` / `ImGee` / `DynaXPLM`), redesigned Configuration & Toast UI, live audio previews, Reset Preview cards, dual-target Markdown/PDF in-sim manuals, and unified CMake + 3-OS CI

### 8.3 Versions history
- 2.8 Fix xp crashes at exit on linux platform
- 2.7 Fix EASM (Excessive Approach Speed Monitor) calculation when override datarefs are used, update ND_overlays.cfg file, adding : FF B777 V2
- 2.6 Revamped config window, update ND_overlays.cfg file, adding : FF B757, Toliss A339
- 2.5 Update ND_overlays.cfg file, adding : Ghansen's Gulfstream G-IV, Toliss A340, Sparky Boeing 747-400 and 747-400LCF
- 2.4 Adding compatibility with new Xp12 weather Datarefs
- 2.3 Rebuild with updated libs bringing Xp12 and Apple Silicon compatiblity
- 2.2 Severals fixes and remove 32bits arch
- 2.1 Several fixes and add ND messages for several aircrafts
- 2.0 Initial version

### 8.4 License
X-RAAS is open-source software distributed under the terms of the **Common Distribution and Development License**. A copy of the license text is included in the software package in the `COPYING` file. The quick'n'dirty of the terms of this license:

1. You can copy, modify, run and use X-RAAS in any way you want.
2. You can redistribute your copies (whether modified or not) and even sell X-RAAS. You can incorporate X-RAAS into your own projects (whether open-source or not).
3. If you modify X-RAAS and wish to distribute it in any way, you must share the source code for the modifications you have made to it. If you've made it part of a larger work, you don't have to share the source code for all of your work, only the bits of X-RAAS you've modified. For the full list of terms, refer to the `COPYING` file. An exception to this license are the files under the `Documentation/api` folder. These are distributed under the terms of the MIT License. This pretty much allows you to do whatever you want with them. Refer to the headers of each for the full license text.
