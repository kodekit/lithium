// For tests only, loaded with DYLD_INSERT_LIBRARIES: the browser process uses
// the local network at its start, in the way that LN_MODE names.
#import <Foundation/Foundation.h>
#import <arpa/inet.h>
#import <fcntl.h>
#import <ifaddrs.h>
#import <net/if.h>

// Apple's technical note TN3179: this asks without sending anything.
static void ConnectUDP(void) {
  struct ifaddrs* list = NULL;
  getifaddrs(&list);
  for (struct ifaddrs* i = list; i; i = i->ifa_next) {
    if (!(i->ifa_flags & IFF_BROADCAST) || !i->ifa_addr ||
        i->ifa_addr->sa_family != AF_INET6) {
      continue;
    }
    struct sockaddr_in6 address = *(struct sockaddr_in6*)i->ifa_addr;
    if (!IN6_IS_ADDR_LINKLOCAL(&address.sin6_addr)) {
      continue;
    }
    address.sin6_port = htons(9);
    address.sin6_addr.s6_addr[15] ^= 1;
    int s = socket(AF_INET6, SOCK_DGRAM, 0);
    int result = connect(s, (struct sockaddr*)&address, sizeof(address));
    NSLog(@"LNTEST udp %s: %d %s", i->ifa_name, result,
          result ? strerror(errno) : "");
    close(s);
  }
  freeifaddrs(list);
}

static void ConnectTCP(void) {
  struct sockaddr_in address = {sizeof(address), AF_INET, htons(81)};
  inet_pton(AF_INET, getenv("LN_GATEWAY"), &address.sin_addr);
  int s = socket(AF_INET, SOCK_STREAM, 0);
  fcntl(s, F_SETFL, O_NONBLOCK);
  int result = connect(s, (struct sockaddr*)&address, sizeof(address));
  NSLog(@"LNTEST tcp: %d %s", result, result ? strerror(errno) : "");
}

// Logs the UDP connections of the browser itself to the discard port.
static int LoggedConnect(int s, const struct sockaddr* to, socklen_t length) {
  int result = connect(s, to, length);
  int error = errno;
  if (to->sa_family == AF_INET6 &&
      ((const struct sockaddr_in6*)to)->sin6_port == htons(9)) {
    NSLog(@"LNTEST connect %{public}s scope %u: %d %{public}s",
          NSThread.isMainThread ? "main" : "other",
          ((const struct sockaddr_in6*)to)->sin6_scope_id, result,
          result ? strerror(error) : "");
  }
  errno = error;
  return result;
}

__attribute__((used, section("__DATA,__interpose"))) static struct {
  const void* replacement;
  const void* original;
} interpose = {(const void*)LoggedConnect, (const void*)connect};

static NSNetServiceBrowser* browser;

__attribute__((constructor)) static void Install(void) {
  const char* mode = getenv("LN_MODE");
  if (!mode || ![NSProcessInfo.processInfo.processName isEqual:@"Lithium"]) {
    return;
  }
  dispatch_after(dispatch_time(DISPATCH_TIME_NOW, atoi(getenv("LN_DELAY")) * NSEC_PER_SEC),
                 strcmp(getenv("LN_THREAD"), "main") ? dispatch_get_global_queue(0, 0) : dispatch_get_main_queue(), ^{
                   if (!strcmp(mode, "udp")) {
                     ConnectUDP();
                   } else if (!strcmp(mode, "tcp")) {
                     ConnectTCP();
                   } else if (!strcmp(mode, "browse")) {
                     browser = [[NSNetServiceBrowser alloc] init];
                     [browser searchForServicesOfType:@"_googlecast._tcp."
                                             inDomain:@"local."];
                     NSLog(@"LNTEST browse");
                   }
                 });
}
