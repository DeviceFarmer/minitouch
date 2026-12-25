// Host test for jni/minitouch/forward.c: what minitouch sends to STFService
// to lift the contacts of a client that is gone.

#include <stdio.h>
#include <string.h>

#include "forward.h"

static const struct
{
  const char* name;
  // The client's commands, one line each.
  const char* lines[8];
  const char* lift;
} scenarios[] = {
  {"no commands", {NULL}, ""},
  {"tap", {"d 0 10 20 0\n", "c\n", "u 0\n", "c\n"}, ""},
  {"contact 0 down", {"d 0 10 20 0\n", "c\n"}, "u 0\nc\n"},
  {"contact 0 down and moved", {"d 0 10 20 0\n", "c\n", "m 0 30 40 0\n", "c\n"}, "u 0\nc\n"},
  {"both down", {"d 0 10 20 0\n", "c\n", "d 1 30 40 0\n", "c\n"}, "u 1\nu 0\nc\n"},
  {"both down and lifted", {"d 0 10 20 0\n", "d 1 30 40 0\n", "c\n", "u 1\n", "c\n", "u 0\n", "c\n"}, ""},
  {"both down and lifted at once", {"d 0 10 20 0\n", "d 1 30 40 0\n", "c\n", "u 0\n", "u 1\n", "c\n"}, ""},
  {"contact 0 lifted, 1 still down", {"d 0 10 20 0\n", "d 1 30 40 0\n", "c\n", "u 0\n", "c\n"}, "u 1\nu 0\nc\n"},
  {"only contact 1 down", {"d 1 10 20 0\n", "c\n"}, "u 1\nu 0\nc\n"},
  {"only contact 1, 2.6.0 has contact 0 down", {"d 1 10 20 0\n", "c\n", "u 1\n", "c\n"}, "u 1\nu 0\nc\n"},
  {"lifted in a commit that 2.6.0 drops", {"d 0 10 20 0\n", "c\n", "m 0 1 1 0\n", "m 1 1 1 0\n", "u 0\n", "c\n", "c\n"}, "u 0\nc\n"},
  {"contact 0 lifted before 1", {"d 0 10 20 0\n", "d 1 30 40 0\n", "c\n", "u 0\n", "c\n", "u 1\n", "c\n"}, ""},
  {"moved and lifted at once, 2.6.0 has contact 1 down", {"d 0 10 20 0\n", "c\n", "m 0 30 40 0\n", "u 0\n", "c\n"}, "u 0\nc\n"},
  {"uncommitted down", {"d 0 10 20 0\n"}, ""},
  {"uncommitted up", {"d 0 10 20 0\n", "c\n", "u 0\n"}, "u 0\nc\n"},
  {"uncommitted move", {"d 0 10 20 0\n", "c\n", "m 0 30 40 0\n"}, "u 0\nc\n"},
  {"down and up in one commit, 2.6.0 has contact 1 down", {"d 0 10 20 0\n", "u 0\n", "c\n"}, "u 0\nc\n"},
  {"up and move without a down", {"u 0\n", "m 0 10 20 0\n", "c\n"}, ""},
  {"reset, which older agents ignore", {"d 0 10 20 0\n", "c\n", "r\n"}, "u 0\nc\n"},
  {"wait", {"d 0 10 20 0\n", "c\n", "w 10\n"}, "u 0\nc\n"},
  {"contacts out of range", {"d -1 1 1 0\n", "d 10 1 1 0\n", "d 4294967296 1 1 0\n", "c\n"}, ""},
  {"commit cut off before its line end", {"d 0 10 20 0\n", "c"}, "u 0\nc\n"},
};

static void forward(forwarded_t* forwarded, const char* line)
{
  forward_before(forwarded, line);
  forward_after(forwarded, line);
}

int main(void)
{
  char commands[FORWARD_LIFT_SIZE];
  char line[20];
  int failures = 0;
  int contact;
  size_t i, j;
  forwarded_t forwarded;

  for (i = 0; i < sizeof(scenarios) / sizeof(scenarios[0]); ++i)
  {
    memset(&forwarded, 0, sizeof(forwarded));
    commands[0] = 0;

    for (j = 0; j < 8 && scenarios[i].lines[j] != NULL; ++j)
      forward(&forwarded, scenarios[i].lines[j]);

    if (forward_lift(&forwarded, commands) != (int) strlen(scenarios[i].lift)
      || strcmp(commands, scenarios[i].lift) != 0)
    {
      printf("FAIL %s: got \"%s\"\n", scenarios[i].name, commands);
      failures += 1;
    }
  }

  // Everything down at once fills the buffer exactly.
  memset(&forwarded, 0, sizeof(forwarded));
  for (contact = 0; contact < MAX_SUPPORTED_CONTACTS; ++contact)
  {
    snprintf(line, sizeof(line), "d %d 1 1 0\n", contact);
    forward(&forwarded, line);
  }
  forward(&forwarded, "c\n");
  if (forward_lift(&forwarded, commands) != FORWARD_LIFT_SIZE - 1)
  {
    printf("FAIL all contacts down: got \"%s\"\n", commands);
    failures += 1;
  }

  // A signal while a commit is being forwarded: it may or may not have
  // reached the device.
  memset(&forwarded, 0, sizeof(forwarded));
  forward(&forwarded, "d 0 1 1 0\n");
  forward_before(&forwarded, "c\n");
  if (forward_lift(&forwarded, commands) == 0)
  {
    printf("FAIL signal while a down is committed\n");
    failures += 1;
  }
  forward_after(&forwarded, "c\n");
  forward(&forwarded, "u 0\n");
  forward_before(&forwarded, "c\n");
  if (forward_lift(&forwarded, commands) == 0)
  {
    printf("FAIL signal while an up is committed\n");
    failures += 1;
  }

  if (failures)
  {
    printf("%d failure(s)\n", failures);
    return 1;
  }

  printf("All forwarding checks passed\n");
  return 0;
}
