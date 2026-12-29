char *tzname[2] = {"UTC", "UTC"}; long timezone; int daylight; void tzset(void) {}
#include <unistd.h>
long crexx_host_write_stderr(const char *p, size_t n) { return (long)write(2, p, n); }
