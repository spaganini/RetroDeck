#pragma once
// Low-precision Moon position (accuracy: a few minutes on rise/set)
#include <math.h>
#include <time.h>
#define MRAD(x) ((x) * 0.017453292519943295)

struct MoonPos { double lon, lat, sunLon; };

static MoonPos moonPos(time_t t) {
  double d = t / 86400.0 - 10957.5;                     // days since J2000
  double M  = MRAD(134.963 + 13.064993 * d);            // Moon anomaly
  double F  = MRAD(93.272 + 13.229350 * d);             // argument of latitude
  double D  = MRAD(297.850 + 12.190749 * d);            // mean elongation
  double Ms = MRAD(357.529 + 0.98560028 * d);           // Sun anomaly
  MoonPos p;
  p.lon = MRAD(218.316 + 13.176396 * d + 6.289 * sin(M) + 1.274 * sin(2 * D - M)
               + 0.658 * sin(2 * D) - 0.186 * sin(Ms));
  p.lat = MRAD(5.128 * sin(F));
  p.sunLon = MRAD(280.459 + 0.98564736 * d + 1.915 * sin(Ms) + 0.020 * sin(2 * Ms));
  return p;
}

// Altitude above the horizon (radians) seen from lat/lon (degrees, east positive)
static double moonAlt(time_t t, double lat, double lon) {
  double d = t / 86400.0 - 10957.5, e = MRAD(23.4397);
  MoonPos p = moonPos(t);
  double ra  = atan2(sin(p.lon) * cos(e) - tan(p.lat) * sin(e), cos(p.lon));
  double dec = asin(sin(p.lat) * cos(e) + cos(p.lat) * sin(e) * sin(p.lon));
  double H = MRAD(280.16 + 360.9856235 * d + lon) - ra;
  return asin(sin(MRAD(lat)) * sin(dec) + cos(MRAD(lat)) * cos(dec) * cos(H));
}

// Moonrise and moonset during the local day containing 'now'; 0 = none that day
static void moonRiseSet(time_t now, double lat, double lon, time_t& rise, time_t& set) {
  struct tm tmv;
  localtime_r(&now, &tmv);
  tmv.tm_hour = tmv.tm_min = tmv.tm_sec = 0;
  tmv.tm_isdst = -1;
  time_t start = mktime(&tmv);
  const double h0 = MRAD(0.125);
  double prev = moonAlt(start, lat, lon) - h0;
  rise = set = 0;
  for (int s = 600; s <= 86400; s += 600) {
    double cur = moonAlt(start + s, lat, lon) - h0;
    if ((prev < 0) != (cur < 0)) {
      time_t x = start + s - 600 + (time_t)(600 * prev / (prev - cur));
      if (cur >= 0) rise = x; else set = x;
    }
    prev = cur;
  }
}

// elongation 0..2pi: 0 new, pi/2 first quarter, pi full, 3pi/2 last quarter
static double moonElongation(time_t t) {
  MoonPos p = moonPos(t);
  double a = fmod(p.lon - p.sunLon, 2 * M_PI);
  return a < 0 ? a + 2 * M_PI : a;
}

static const char* moonName(double a) {
  static const char* N[8] = {"New moon", "Wax. crescent", "First quarter", "Wax. gibbous",
                             "Full moon", "Wan. gibbous", "Last quarter", "Wan. crescent"};
  return N[(int)floor(a / (M_PI / 4) + 0.5) % 8];
}
