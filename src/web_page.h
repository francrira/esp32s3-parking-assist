#pragma once
#include <Arduino.h>

// Single-page dashboard served at "/"; it polls /api/status
const char* web_index_html();
