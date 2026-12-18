#include <ctime>

extern "C" {

static time_t mock_current_time = 1000000;

void set_mock_time(time_t t) {
    mock_current_time = t;
}

time_t __wrap_time(time_t *t) {
    if (t != nullptr) {
        *t = mock_current_time;
    }
    return mock_current_time;
}

time_t __real_time(time_t *t);

}
