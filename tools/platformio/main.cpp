#include <Arduino.h>

#if defined(EPD_EXAMPLE_B98_BWR)
#include "../../examples/ESP32S3/EPD_E2B98JS0B5_ESP32S3/EPD_E2B98JS0B5_ESP32S3.ino"
#elif defined(EPD_EXAMPLE_741_BW)
#include "../../examples/ESP32S3/EPD_741CS086_ESP32S3/EPD_741CS086_ESP32S3.ino"
#elif defined(EPD_EXAMPLE_741_SHOWCASE)
#include "../../examples/ESP32S3/Official_Showcase_ESP32S3_741CS086/Official_Showcase_ESP32S3_741CS086.ino"
#else
#include "../../examples/ESP32S3/EPD_B98_OTP_ESP32S3/EPD_B98_OTP_ESP32S3.ino"
#endif
