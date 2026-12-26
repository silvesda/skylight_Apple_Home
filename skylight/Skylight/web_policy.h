#pragma once
#include <cstring>
#include <strings.h>

namespace mobile {
// No user accounts. Only serve the two local names in the QR/display.
// Reject cross-site browser submissions and non-local Host values.
static bool localHost(const char *host,const char *address){
  return *host && (!strcasecmp(host,"skylight.local:8080") ||
                   !strcasecmp(host,"skylight.local.:8080") || !strcmp(host,address));
}
static bool samePage(const char *host,const char *origin,const char *header){
  if(strcmp(header,"web"))return false;
  return !*origin || (!strncasecmp(origin,"http://",7)&&!strcasecmp(host,origin+7));
}
}
