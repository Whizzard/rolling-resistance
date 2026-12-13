// The firmware's calc functions vmrr_api.py needs, so the server carries no copy of them (2026-12-13):
//   calc_cli runid <tire> <etrto> <epoch>             run id as the stand makes it (calc/runid.h)
//   calc_cli bifilar <kg> <d_mm> <l_mm> <n> <t_s>     J_wheel from the bifilar pendulum (calc/bifilar.h), "" if implausible
//   calc_cli stale <j_old> <j_new> <m_old> <m_new>    1 if a wheel model no longer fits (calc/wheelmodel.h), "nan" = none
// Built by tools/vmrr_api/deploy.sh on the server.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "config.h"
#include "calc/bifilar.h"
#include "calc/runid.h"
#include "calc/wheelmodel.h"

int main(int argc, char** argv) {
  if (argc == 5 && !strcmp(argv[1], "runid")) {
    char id[RUN_ID_LEN];
    calc::runId(id, sizeof(id), argv[2], argv[3], static_cast<uint32_t>(strtoul(argv[4], nullptr, 10)));
    printf("%s\n", id);
    return 0;
  }
  if (argc == 7 && !strcmp(argv[1], "bifilar")) {
    const float j = calc::bifilarJ(atof(argv[2]), atof(argv[3]), atof(argv[4]), atof(argv[5]), atof(argv[6]));
    if (!std::isnan(j)) printf("%.5f\n", j); else printf("\n");
    return 0;
  }
  if (argc == 6 && !strcmp(argv[1], "stale")) {
    printf("%d\n", calc::wheelModelStale(atof(argv[2]), atof(argv[3]), atof(argv[4]), atof(argv[5])) ? 1 : 0);
    return 0;
  }
  fprintf(stderr, "usage: calc_cli runid <tire> <etrto> <epoch> | bifilar <kg> <d_mm> <l_mm> <n> <t_s> | stale <j_old> <j_new> <m_old> <m_new>\n");
  return 2;
}
