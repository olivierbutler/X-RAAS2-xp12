<!-- doc-style-pdf: preset=manual toc=2 -->
<!-- doc-style-ui: h1-scale=1.80 h2-scale=1.36 h3-scale=1.12 h4-scale=1.02 h1-space=2 h2-space=10 h3-space=6 h4-space=4 h1-space-after=4 h2-space-after=4 h3-space-after=1 h4-space-after=0 -->

# X-RAAS 2.8 User Manual

<!-- NOTE: This Markdown (.md) file is the canonical source document used by X-RAAS2's built-in in-sim documentation viewer and PDF generator. -->
<!-- For standalone reading outside X-Plane, please open the formatted PDF version at Documentation/X-RAAS2_User_Manual.pdf instead. -->

> [!TIP]
> You can read and search this User Manual live inside X-Plane (in 2D, Pop-Out, or VR) from **Plugins > X-RAAS > View Documentation > User Manual (In-Sim)** or directly from the **Configuration Scopes** help card in the X-RAAS Configuration window.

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
To invoke the graphical configuration interface, choose "Plugins" -> "X-RAAS" -> "X-RAAS configuration" from the simulator's main menu. This will bring up the main configuration window shown in Figure 21, Figure 22 and Figure 23.

<!-- keep-together -->
![Graphical configuration](<images/config_window_1.png =80% center lightbox>)
<!-- /keep-together -->

<!-- keep-together -->
![Graphical configuration](<images/config_window_2.png =80% center lightbox>)
<!-- /keep-together -->

<!-- keep-together -->
![Graphical configuration](<images/config_window_3.png =80% center lightbox>)
<!-- /keep-together -->

When open, the window will reflect the state of the current configuration of X-RAAS. You can make changes to the configuration and save it, or reset it to a default state. The following table explains what every control in the configuration window does:

<!-- table-preset: cols=40,430,68,250 -->
| **#** | **Description** | **Default** | **Config Param** |
| :--- | :--- | :--- | :--- |
| **[1]** | The master ON/OFF switch.<br/> **ON:** X-RAAS starts up if the current aircraft is compatible.<br/> **OFF:** X-RAAS startup is completely inhibited. | **ON** | `enabled` |
| **[2]** | Switches the unit of measure for distances used.<br/> **ON:** use feet as the unit of measure in annunciations.<br/> **OFF:** use meters as the unit of measure in annunciations.<br/> This setting doesn't affect the units used in the configuration interface. The configuration interface always requires lengths and distances to be specified in meters. | **ON** | `use_imperial` |
| **[3]** | X-RAAS has the option of pronouncing single-digit runways with or without prepending a leading '0'. Prepending '0' is ICAO-standard nomenclature, whereas not prepending '0' is used in FAA-governed territories.<br/> **ON:** pronounce single-digit runway numbers without a leading '0' (e.g. '1L').<br/> **OFF:** pronounce single-digit runway numbers with a leading '0' (e.g. '01L'). | **OFF** | `us_runway_numbers` |
| **[4]** | Sets the aural annunciation voice gender.<br/> **ON:** the voice of aural annunciations is female.<br/> **OFF:** the voice of aural annunciations is male. | **ON** | `voice_female` |
| **[5]** | During runway distance remaining or available annunciations, selects whether the units of measure used in the annunciation are appended to the initial annunciation (subsequent annunciations omit the units).<br/> **ON:** append the units of measure used to initial distance annunciations.<br/> **OFF:** don't append the units of measure used to distance annunciations. | **ON** | `speak_units` |
| **[6]** | If a late touchdown on landing is detected, this setting controls what nomenclature is used to annunciate this fact:<br/> **ON:** annunciate late touchdown as 'DEEP LANDING'.<br/> **OFF:** annunciate late touchdown as 'LONG LANDING'.<br/> This setting does not control whether the long landing monitor is enabled. Refer to section [4.16 Long landing/Deep landing](#416-long-landingdeep-landing) for more information. | **OFF** | `say_deep_landing` |
| **[7]** | Controls whether X-RAAS startup is allowed if the current aircraft is detected to be a helicopter.<br/> **ON:** permit startup if the current aircraft is a helicopter.<br/> **OFF:** inhibit startup if the current aircraft is a helicopter.<br/> This setting doesn't affect other compatibility checks, such as the minimum number of engines allowed or the minimum MTOW limit. Refer to section [3.1 Aircraft type requirements](#31-aircraft-type-requirements) for more information.<br/> NOTE: this option is omitted when X-RAAS is distributed as part of an aircraft package. | **OFF** | `allow_helos` |
| **[8]** | On startup, X-RAAS displays a message at the bottom of the screen for 4 seconds to indicate that it is operating correctly and what units of measure are used for distance callouts, e.g: <br/>- "Runway Awareness OK, Feet."<br/>- "Runway Awareness OK, Meters."<br/> **ON:** display of the startup message is enabled.<br/> **OFF:** display of the startup message is inhibited.<br/> This setting doesn't control startup of X-RAAS itself.<br/> NOTE: this option is omitted when X-RAAS is distributed as part of an aircraft package. | **ON** | `startup_notify` |
| **[9]** | When the currently loaded aircraft doesn't meet the minimum requirements for X-RAAS to activate, X-RAAS displays a short message at the bottom of the screen to point out that it is auto-inhibited. This option controls whether this auto-inhibition message is displayed.<br/> **ON:** the display of the auto-inhibition message is enabled.<br/> **OFF:** the display of the auto-inhibition message is disabled.<br/> NOTE: this option is omitted when X-RAAS is distributed as part of an aircraft package. | **ON** | `auto_disable_notify` |
| **[10]** | **ON:** while the simulator view is external, audible playback and display of visual overlay annunciations is inhibited.<br/> **OFF:** while the simulator view is external, audible playback and display of visual overlay annunciations is permitted. | **ON** | `disable_ext_view` |
| **[11]** | Controls whether the issuing of visual annunciations is enabled, irrespective of whether on the fallback screen overlay or on the aircraft's ND.<br/> **ON:** permit issuing visual alerts on the ND or the screen overlay.<br/> **OFF:** inhibit issuing visual alerts on the ND and the screen overlay.<br/> Refer to section [3.2.2 Visual annunciations](#322-visual-annunciations) for more information. | **ON** | `nd_alerts_enabled` |
| **[12]** | Controls whether visual annunciations are allowed to be displayed using the fallback screen overlay.<br/> **ON:** permit display of visual alerts using the screen overlay.<br/> **OFF:** inhibit display of visual alerts using the on-screen overlay.<br/> This doesn't inhibit the issuing of visual alerts, only their display on the overlay. If the aircraft model provides display of visual alerts in the virtual cockpit, those will be displayed even if this setting is set to OFF. Refer to section [3.2.2 Visual annunciations](#322-visual-annunciations) for more information. | **ON** | `nd_alert_overlay_enabled` |
| **[13]** | On aircraft which provide visual alert integration into the visual cockpit, X-RAAS will attempt to avoid showing the fallback screen overlay so as not to disturb the pilot by duplicate messages out of the virtual instrument frame. This setting allows you to override this behavior and force the display of the screen overlay.<br/> **ON:** permit display of visual alerts using the fallback on-screen overlay.<br/> **OFF:** inhibit display of visual alerts using the on-screen overlay.<br/> Refer to section [3.2.2 Visual annunciations](#322-visual-annunciations) for more information. | **OFF** | `nd_alert_overlay_force` |
| **[14]** | Some aircraft models do not properly set the required datarefs for X-RAAS to detect electrical power being applied to the aircraft's avionics systems, resulting in X-RAAS being inoperable.<br/> **ON:** permit startup even if insufficient power is being applied to the aircraft's electrical buses.<br/> **OFF:** inhibit startup unless sufficient power is being applied to the aircraft's electrical buses. | **OFF** | `override_electrical` |
| **[15]** | During replays, aircraft position can behave in strange and non-predictable ways, which can cause X-RAAS to give spurious annunciations.<br/> **ON:** permit X-RAAS operation even if the simulator is currently in replay mode.<br/> **OFF:** inhibit X-RAAS operation if the simulator is currently in replay mode. | **OFF** | `override_replay` |
| **[16]** | In case you encounter compatibility issues with audio playback from X-RAAS and any other remedy is unavailable, you can force X-RAAS to play aural annunciations using the host operating system's text-to-speech function.<br/> **ON:** use the host operating system's text-to-speech function.<br/> **OFF:** use X-RAAS's own audio playback.<br/> NOTE: this feature is not available on Linux. | **OFF** | `use_tts` |
| **[17]** | When generating audio, X-RAAS can either use a dedicated OpenAL audio context, or a context shared with the rest of X-Plane. Certain audio drivers on Windows are known not to properly support multiple OpenAL contexts. If you encounter audio playback issues in that case, try to switch X-RAAS to use a shared audio context.<br/> **ON:** X-RAAS should use an OpenAL audio driver context shared with the rest of X-Plane.<br/> **OFF:** X-RAAS should use its own dedicated OpenAL audio driver context.<br/> NOTE: operating using a shared context can result in compatibility issues with certain 3rd party plugins and aircraft. | **OFF** | `openal_shared` |
| **[18]** | **ON:** the approaching runway on ground monitor is enabled.<br/> **OFF:** the approaching runway on-ground monitor is disabled.<br/> Refer to section [4.1 Approaching a runway on the ground](#41-approaching-a-runway-on-the-ground) for more information. | **ON** | `apch_rwy_on_gnd_mon` |
| **[19]** | **ON:** the approaching runway in air monitor is enabled.<br/> **OFF:** the approaching runway in air monitor is disabled.<br/> Refer to section [4.11 Approaching a runway to land](#411-approaching-a-runway-to-land) for more information. | **ON** | `apch_rwy_in_air_mon` |
| **[20]** | **ON:** the approaching short runway in air monitor is enabled.<br/> **OFF:** the approaching short runway in air monitor is disabled.<br/> Refer to section [4.11 Approaching a runway to land](#411-approaching-a-runway-to-land) for more information. | **ON** | `apch_rwy_in_air_short_mon` |
| **[21]** | **ON:** the on-runway lineup monitor is enabled.<br/> **OFF:** the on-runway lineup monitor is disabled.<br/> Refer to section [4.2 Lined up on runway for takeoff](#42-lined-up-on-runway-for-takeoff) for more information. | **ON** | `on_rwy_lineup_mon` |
| **[22]** | **ON:** the on-runway (short runway) lineup monitor is enabled.<br/> **OFF:** the on-runway (short runway) lineup monitor is disabled.<br/> Refer to section [4.4 Lined up on runway too short for takeoff](#44-lined-up-on-runway-too-short-for-takeoff) for more information. | **ON** | `on_rwy_lineup_short_mon` |
| **[23]** | **ON:** the on-runway lineup late flap selection monitor is enabled.<br/> **OFF:** the on-runway lineup late flap selection monitor is disabled.<br/> Refer to section [4.2 Lined up on runway for takeoff](#42-lined-up-on-runway-for-takeoff) for more information. | **ON** | `on_rwy_lineup_flaps_mon` |
| **[24]** | **ON:** the short runway takeoff monitor is enabled.<br/> **OFF:** the short runway takeoff monitor is disabled.<br/> Refer to section [4.5 Short runway takeoff](#45-short-runway-takeoff) for more information. | **ON** | `on_rwy_tkoff_short_mon` |
| **[25]** | **ON:** the on-runway extended holding monitor is enabled.<br/> **OFF:** the on-runway extended holding monitor is disabled.<br/> Refer to section [4.3 Extended holding on a runway](#43-extended-holding-on-a-runway) for more information. | **ON** | `on_rwy_hold_mon` |
| **[26]** | **ON:** the taxiway takeoff monitor is enabled.<br/> **OFF:** the taxiway takeoff monitor is disabled.<br/> Refer to section [4.6 Taxiway takeoff](#46-taxiway-takeoff) for more information. | **ON** | `twy_tkoff_mon` |
| **[27]** | **ON:** distance remaining callouts on landing are enabled.<br/> **OFF:** distance remaining callouts on landing are disabled.<br/> Refer to section [4.17 Landing rollout runway length remaining](#417-landing-rollout-runway-length-remaining) for more information. | **ON** | `dist_rmng_land_mon` |
| **[28]** | **ON:** distance remaining callouts on rejected takeoff are enabled.<br/> **OFF:** distance remaining callouts on rejected takeoff are disabled.<br/> Refer to section [4.8 Rejected takeoff](#48-rejected-takeoff) for more information. | **ON** | `dist_rmng_rto_mon` |
| **[29]** | **ON:** the taxiway landing monitor is enabled.<br/> **OFF:** the taxiway landing monitor is disabled.<br/> Refer to section [4.15 Attempting to land on a parallel taxiway](#415-attempting-to-land-on-a-parallel-taxiway) for more information. | **ON** | `twy_land_mon` |
| **[30]** | **ON:** the runway ending distance remaining callout is enabled.<br/> **OFF:** the runway ending distance remaining callout is disabled. | **ON** | `rwy_end_mon` |
| **[31]** | **ON:** the 'TOO HIGH' approach monitor upper gate (950-600 ft AFE) is enabled.<br/> **OFF:** the 'TOO HIGH' approach monitor upper gate is disabled.<br/> Refer to section [4.13 Steep descent late in the approach to land](#413-steep-descent-late-in-the-approach-to-land) for more information. | **ON** | `apch_too_high_upper_mon` |
| **[32]** | **ON:** the 'TOO HIGH' approach monitor lower gate (600-450 ft AFE) is enabled.<br/> **OFF:** the 'TOO HIGH' approach monitor lower gate is disabled.<br/> Refer to section [4.13 Steep descent late in the approach to land](#413-steep-descent-late-in-the-approach-to-land) for more information. | **ON** | `apch_too_high_lower_mon` |
| **[33]** | **ON:** the 'TOO FAST' approach monitor upper gate (950-600 ft AFE) is enabled.<br/> **OFF:** the 'TOO FAST' approach monitor upper gate is disabled.<br/> Refer to section [4.14 Excessive airspeed on approach](#414-excessive-airspeed-on-approach) for more information. | **ON** | `apch_too_fast_upper_mon` |
| **[34]** | **ON:** the 'TOO FAST' approach monitor lower gate (600-450 ft AFE) is enabled.<br/> **OFF:** the 'TOO FAST' approach monitor lower gate is disabled.<br/> Refer to section [4.14 Excessive airspeed on approach](#414-excessive-airspeed-on-approach) for more information. | **ON** | `apch_too_fast_lower_mon` |
| **[35]** | **ON:** the late flap selection approach monitor upper gate (950-600 ft AFE) is enabled.<br/> **OFF:** the late flap selection approach monitor upper gate is disabled.<br/> Refer to section [4.12 Late flap selection during approach to land](#412-late-flap-selection-during-approach-to-land) for more information. | **ON** | `apch_flaps_upper_mon` |
| **[36]** | **ON:** the late flap selection approach monitor lower gate (600-450 ft AFE) is enabled.<br/> **OFF:** the late flap selection approach monitor lower gate is disabled.<br/> Refer to section [4.12 Late flap selection during approach to land](#412-late-flap-selection-during-approach-to-land) for more information. | **ON** | `apch_flaps_lower_mon` |
| **[37]** | The conditions checked depend on the lower gate setting of the respective approach monitor.<br/> **ON:** the unstable approach monitor is enabled.<br/> **OFF:** the unstable approach monitor is disabled.<br/> Refer to sections [4.13 Steep descent late in the approach to land](#413-steep-descent-late-in-the-approach-to-land), [4.14 Excessive airspeed on approach](#414-excessive-airspeed-on-approach) and [4.12 Late flap selection during approach to land](#412-late-flap-selection-during-approach-to-land) for more information. | **ON** | `apch_unstable_mon` |
| **[38]** | **ON:** the QNE altimeter setting monitor mode is enabled.<br/> **OFF:** the QNE altimeter setting monitor mode is disabled.<br/> Refer to section [4.9 Altimeter setting climbing through transition altitude](#49-altimeter-setting-climbing-through-transition-altitude) for more information. | **ON** | `altm_qne_mon` |
| **[39]** | **ON:** the QNH altimeter setting monitor mode is enabled.<br/> **OFF:** the QNH altimeter setting monitor mode is disabled.<br/> Refer to section [4.10 Altimeter setting descending through transition level](#410-altimeter-setting-descending-through-transition-level) for more information. | **ON** | `altm_qnh_mon` |
| **[40]** | **ON:** the QFE altimeter setting monitor mode is enabled.<br/> **OFF:** the QFE altimeter setting monitor mode is disabled.<br/> Refer to section [4.10 Altimeter setting descending through transition level](#410-altimeter-setting-descending-through-transition-level) for more information. | **OFF** | `altm_qfe_mon` |
| **[41]** | **ON:** the long landing monitor is enabled.<br/> **OFF:** the long landing monitor is disabled.<br/> Refer to section [4.16 Long landing/Deep landing](#416-long-landingdeep-landing) for more information. | **ON** | `long_land_mon` |
| **[42]** | **ON:** the late rotation on takeoff monitor is enabled.<br/> **OFF:** the late rotation on takeoff monitor is disabled.<br/> Refer to section [4.7 Late rotation on takeoff](#47-late-rotation-on-takeoff) for more information. | **ON** | `late_rotation_mon` |
| **[43]** | The relative audio volume for aural annunciations. | **100** | `voice_volume` |
| **[44]** | Minimum number of engines the aircraft must have for it to be considered an "airliner" and permit X-RAAS startup.<br/> NOTE: this option is omitted when X-RAAS is distributed as part of an aircraft package. | **2** | `min_engines` |
| **[45]** | Lowest value of the aircraft's Maximum TakeOff Weight (MTOW) for it to be considered an "airliner" and permit X-RAAS startup.<br/> NOTE: this option is omitted when X-RAAS is distributed as part of an aircraft package. | **5700** | `min_mtow` |
| **[46]** | The minimum runway length remaining that is considered to be safe for conducting a takeoff. If the runway length remaining is less than this value, caution annunciations will be issued.<br/> Refer to section [4.3 Extended holding on a runway](#43-extended-holding-on-a-runway) for more information. | **1000** | `min_takeoff_dist` |
| **[47]** | The minimum runway length remaining that is considered to be safe for conducting a landing. If the runway length remaining is less than this value, caution annunciations will be issued.<br/> Refer to section [4.11 Approaching a runway to land](#411-approaching-a-runway-to-land) for more information. | **800** | `min_landing_dist` |
| **[48]** | The minimum runway length remaining by which if the aircraft hasn't initiated rotation, X-RAAS will start issuing runway length remaining annunciations to warn of rapidly approaching the runway end.<br/> Refer to section [4.7 Late rotation on takeoff](#47-late-rotation-on-takeoff) for more information. | **400** | `min_rotation_dist` |
| **[49]** | The minimum pitch angle relative to the runway slope above which X-RAAS considers the aircraft to have initiated rotation for takeoff.<br/> Refer to section [4.7 Late rotation on takeoff](#47-late-rotation-on-takeoff) for more information. | **3** | `min_rotation_angle` |
| **[50]** | On landing, do not initiate runway length remaining annunciations as long as the runway length remaining is above this value.<br/> Refer to section [4.17 Landing rollout runway length remaining](#417-landing-rollout-runway-length-remaining) for more information. | **1600** | `dist_dist_cutoff` |
| **[51]** | Issue the first "ON RUNWAY" annunciation for extended holding on the runway after this number of seconds have elapsed.<br/> Refer to section [4.3 Extended holding on a runway](#43-extended-holding-on-a-runway) for more information. | **60** | `on_rwy_warn_initial` |
| **[52]** | Issue subsequent "ON RUNWAY" annunciations for extended holding on the runway after this number of seconds have elapsed.<br/> Refer to section [4.3 Extended holding on a runway](#43-extended-holding-on-a-runway) for more information. | **120** | `on_rwy_warn_repeat` |
| **[53]** | Maximum number of "ON RUNWAY" annunciations issued for extended holding on the runway. Refer to section [4.3 Extended holding on a runway](#43-extended-holding-on-a-runway) for more information. | **3** | `on_rwy_warn_max_n` |
| **[54]** | Maximum glidepath angle multiplier for the "TOO HIGH" approach monitor.<br/> Refer to section [4.13 Steep descent late in the approach to land](#413-steep-descent-late-in-the-approach-to-land) for more information. | **2** | `gpa_limit_mult` |
| **[55]** | Maximum absolute glidepath angle for the "TOO HIGH" approach monitor.<br/> Refer to section [4.13 Steep descent late in the approach to land](#413-steep-descent-late-in-the-approach-to-land) for more information. | **2** | `gpa_limit_max` |
| **[56]** | Maximum distance from the approach threshold above which if the aircraft has not yet touched down, the landing is considered a long/deep landing.<br/> Refer to section [4.16 Long landing/Deep landing](#416-long-landingdeep-landing) for more information. | **610** | `long_land_lim_abs` |
| **[57]** | Fraction of the runway length from the approach threshold above which if the aircraft has not yet touched down, the landing is considered a long/deep landing..<br/> Refer to section [4.16 Long landing/Deep landing](#416-long-landingdeep-landing) for more information. | **0.25** | `long_land_lim_fract` |
| **[58]** | Minimum relative flap handle position, including and above which the flaps setting is considered a valid flaps setting for landing.<br/> (Relative flap handle position from 0.0 for flaps up to 1.0 for full flaps down).<br/> Refer to section [4.12 Late flap selection during approach to land](#412-late-flap-selection-during-approach-to-land) for more information.<br/> NOTE: this option is omitted when X-RAAS is distributed as part of an aircraft package. | **0.5** | `min_landing_flap` |
| **[59]** | Minimum relative flap handle position, including and above which the flaps setting is considered a valid flaps setting for takeoff.<br/> (Relative flap handle position from 0.0 for flaps up to 1.0 for full flaps down).<br/> Refer to section [4.2 Lined up on runway for takeoff](#42-lined-up-on-runway-for-takeoff) for more information.<br/> NOTE: this option is omitted when X-RAAS is distributed as part of an aircraft package. | **0.1** | `min_takeoff_flap` |
| **[60]** | Maximum relative flap handle position, including and below which the flaps setting is considered a valid flaps setting for takeoff.<br/> (Relative flap handle position from 0.0 for flaps up to 1.0 for full flaps down).<br/> Refer to section [4.2 Lined up on runway for takeoff](#42-lined-up-on-runway-for-takeoff) for more information.<br/> NOTE: this option is omitted when X-RAAS is distributed as part of an aircraft package. | **0.75** | `max_takeoff_flap` |
| **[61]** | Number of seconds for which visual alerts are displayed on the ND. | **7** | `nd_alert_timeout` |
| **[62]** | A filter which controls what visual alerts are displayed on the ND:<br/> **ALL:** all visual alerts are displayed (routine, non-routine, caution).<br/> **NON-R:** only non-routine and caution alerts are displayed.<br/> **CAUT:** only caution alerts are displayed. | **ALL** | `nd_alert_filter` |
| **[63]** | Specifies the font file (TTF) to use for the fallback screen overlay. To use a custom font, place the font file into the X-RAAS plugin folder under "data/fonts" and specify its filename here.<br/> To revert to the default font, simply leave this text field empty. | *(auto)* | `nd_alert_overlay_font` |
| **[64]** | The pixel size of the font to use for the ND alert overlay. | **28** | `nd_alert_overlay_font_size` |
| **[65]** | Saves the current configuration into the airline-specific configuration location. See section [5.3 Configuration storage and loading](#53-configuration-storage-and-loading) for more information. | *N/A* | *N/A* |
| **[66]** | Saves the current configuration into the aircraft-specific configuration location. See section [5.3 Configuration storage and loading](#53-configuration-storage-and-loading) for more information. | *N/A* | *N/A* |
| **[67]** | Saves the current configuration as the global configuration location. See section [5.3 Configuration storage and loading](#53-configuration-storage-and-loading) for more information.<br/> NOTE: this option is omitted when X-RAAS is distributed as part of an aircraft package. | *N/A* | *N/A* |
| **[68]** | Removes the airline-specific configuration (if it exists). See section [5.3 Configuration storage and loading](#53-configuration-storage-and-loading) for more information. | *N/A* | *N/A* |
| **[69]** | Removes the aircraft-specific configuration (if it exists). See section [5.3 Configuration storage and loading](#53-configuration-storage-and-loading) for more information. | *N/A* | *N/A* |
| **[70]** | Removes the global configuration (if it exists). See section [5.3 Configuration storage and loading](#53-configuration-storage-and-loading) for more information.<br/> NOTE: this option is omitted when X-RAAS is distributed as part of an aircraft package. | *N/A* | *N/A* |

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

<!-- table-preset: cols=290,96,62,68,62,96 -->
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
The X-RAAS project would like to thank the following people for their valuable help in testing, reporting bugs and suggesting improvements to X-RAAS.

- Chris Hargreaves
- Jean Joubert
- Kyle Madore
- Pascal "[hectopascal](https://www.youtube.com/channel/UCg7RwFfTBq19oIxUkjuo_Ig)" Reichel
- Olivier Butler [v2.3+ builds]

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
