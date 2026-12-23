#pragma once
namespace esphome {
struct ESPTime { int hour=0, minute=0, day_of_month=1, month=1, day_of_week=1; bool valid=true; long timestamp=0; bool is_valid() const { return valid; } };
}
