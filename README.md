# RetroDeckSP<img src="RetroDeck - Amiga Clock.jpg" align="right" width="30%" />
<b>RetroDeckSP</b>: an ESP32-based deck with several vintage computers themes.
Current features:
<li>Clock+Date</li>
<li>Weather + 3-day forecasts</li>
<li>Moon phases (based on date + local position</li>
<li>Three customizable news feeds (from RSS)</li>
<li>each news title may give the corresponding URL as a live-generated QR-code so that the user may read the full news</li>
<li>Several settings available on screen: Zone, Units (Celsius or Farenheit), screen brightness, NTP On/Off</li>
<br />Settings screen is available both by touching clock screen or swiping right past the news screens.
<br /><br />Five vintage computers themes are available:
<li>Amiga,</li>
<li>Commodore 64,</li>
<li>Sinclair ZX Spectrum</li>
<li>a couple of terminal-text themes with simulated scanlines.</li>
<hr>
<b>Update Jan 2nd 2027:</b> added a web server, now the RetroDeckSP may be reached via WiFi at its IP address (as per settings screen) or via <i>retrodeck.local</i>.
<p align="center"><img src="RetroDeckSP  Webpage.png" width="20%"  /></p>
<hr>

<img src="RetroDeck Amiga Weather.jpg" width="30%" /> <img src="RetroDeck Amiga Settings.jpg" width="30%" /> <img src="RetroDeck Green terminal Clock.jpg" width="30%" />

# How it all began...
I started with some code for the ESP32-S3 board (Freenove, with 2.8 inches touch display) acting as a clock, Wi-Fi connected (adjusting time with NTP), along with weather forecast (open data provided), and using the touchscreen to set time-zone.<br />
Then added some widgets to get news from RSS feeds like CNN, BBC and italian ANSA.it; later addes QR-code on-the-fly generation so that the user may read the full news from the original website with a smartphone.<br />
It flips through the screens after 5 seconds, otherwise user may be able to scroll swiping to the left and right through several screens with different information - even a "settings" screen.
Final touch involves giving it some vintage computers-inspired themes: 
<li>Amiga,</li>
<li>Commodore 64,</li>
<li>Sinclair ZX Spectrum</li>
<li>a couple of terminal-text themes.</li>

<img src="RetroDeck Amiga News.jpg" width="30%" /> <img src="RetroDeck ZX Spectrum Clock.jpg" width="30%" /> <img src="RetroDeck Commodore 64 Settings.jpg" width="30%" />

# Requirements
The project runs on Freenove ESP32-S3 Cyd with 2.8" touchscreen display; the board is available (at the moment) for some 30 euros on Amazon (https://www.amazon.com/Freenove-Display-ESP32-S3-240x320-Screen/dp/B0FSQF6FKN?th=1).

Arduino libraries required:
<li>LovyanGFX   (>= 1.1.x)</li>
<li>ArduinoJson (>= 7.x)</li>

# To do...
<del>Web-enabled settings page</del> DONE<br />
Lots of features upcoming, stay tuned :)

# Disclaimer
Idea, concept, ESP32 code by Stefano Paganini - 2026
Part of the Emulator Javascript code built by Claude (C) Anthropic.
All trademarks, service marks, and trade names mentioned on this site are the property of their respective owners.
