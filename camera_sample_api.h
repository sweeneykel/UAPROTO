#pragma once
#include <Arduino.h>
#include "esp_http_server.h"

// Shared encoder/browser sampling coordinator.
namespace camera_sample_api {
// Initialize before starting HTTP; physical sampling needs no browser/server.
bool initialize();
esp_err_t begin(httpd_handle_t server);
// Capture one fresh frame, analyze all squares, update held readings/OLED/LED.
// Serialized with browser sampling; false leaves previous readings intact.
bool captureSample();
// Move the OLED selection by signed steps. Clamps to squares 1..4, never wraps.
// Does not capture or modify readings. Safe alongside browser sampling.
void selectRelative(int8_t steps);
}