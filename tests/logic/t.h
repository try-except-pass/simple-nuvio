// Minimal test harness. A test is named after the rule it checks (R1-R24).
#ifndef NV_T_H
#define NV_T_H
#include <stdio.h>
#include <string.h>

static int t_failed, t_total, t_bad;
static const char *t_name;

#define CHECK(x) do { if (!(x)) { t_failed = 1; \
  printf("  %s:%d: %s\n", __FILE__, __LINE__, #x); } } while (0)
#define CHECK_EQ(a, b) do { long a_ = (long)(a), b_ = (long)(b); if (a_ != b_) { t_failed = 1; \
  printf("  %s:%d: %s = %ld, want %ld\n", __FILE__, __LINE__, #a, a_, b_); } } while (0)
#define RUN(f) do { t_name = #f; t_failed = 0; f(); t_total++; \
  if (t_failed) { t_bad++; printf("FAIL %s\n", t_name); } } while (0)
#define T_END(area) (printf("%s: %d passed, %d failed\n", area, t_total - t_bad, t_bad), t_bad != 0)
#endif
