#include <stdio.h>
#include <stdlib.h>

#include "forward.h"

void forward_before(forwarded_t* forwarded, const char* line)
{
  long contact;

  switch (line[0])
  {
    case 'c':
      forwarded->device_down |= forwarded->down | forwarded->pending;
      forwarded->pending = 0;
      break;
    case 'd':
    case 'm':
    case 'u':
      contact = strtol(line + 1, NULL, 10);
      if (contact < 0 || contact >= MAX_SUPPORTED_CONTACTS)
      {
        break;
      }
      if (line[0] == 'd')
      {
        forwarded->down |= 1u << contact;
        forwarded->pending |= 1u << contact;
      }
      else if (line[0] == 'u')
      {
        forwarded->down &= ~(1u << contact);
      }
      forwarded->used |= 1u << contact;
      forwarded->changes += 1;
      break;
    // 'r' is left out on purpose, STFService up to 2.6.0 ignores it.
    default:
      break;
  }
}

void forward_after(forwarded_t* forwarded, const char* line)
{
  if (line[0] != 'c')
  {
    return;
  }

  // STFService up to 2.6.0 drops a commit with more than two changes. For a
  // single change it reports the last state of contact 0, for two changes
  // that of contacts 0 and 1, whichever have changed. If the client hasn't
  // used one of these, that state is unknown and can be a down. What was down
  // before may still be down in all these cases.
  if ((forwarded->changes == 1 && (forwarded->used & 1) == 1)
    || (forwarded->changes == 2 && (forwarded->used & 3) == 3))
  {
    forwarded->device_down = forwarded->down;
  }

  forwarded->changes = 0;
}

int forward_lift(const forwarded_t* forwarded, char* commands)
{
  int length = 0;
  int contact;

  if (forwarded->device_down == 0)
  {
    return 0;
  }

  // STFService up to 2.6.0 always reports contact 0 when a commit has a
  // single change, so contact 0 has to be there even if it was never down.
  for (contact = MAX_SUPPORTED_CONTACTS - 1; contact >= 0; --contact)
  {
    if (contact == 0 || forwarded->device_down & (1u << contact))
    {
      length += sprintf(commands + length, "u %d\n", contact);
    }
  }

  return length + sprintf(commands + length, "c\n");
}
