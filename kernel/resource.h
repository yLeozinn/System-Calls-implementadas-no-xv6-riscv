#define RLIMIT_AS 0              // limite de memoria do processo
#define RLIM_INFINITY (~0ULL)    // sem limite restrito alem do hardware

struct rlimit {
  uint64 rlim_cur; // limite atual em bytes
  uint64 rlim_max; // limite maximo em bytes
};