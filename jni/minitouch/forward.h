#ifndef MINITOUCH_FORWARD_H
#define MINITOUCH_FORWARD_H

// Keeps track of the contacts a client puts down while its commands are
// forwarded to STFService. Apart from minitouch.c for the same reason as
// touch.h, see test/forward_test.c.

#include "touch.h"

// Room for a "u <contact>\n" for every contact, a "c\n" and the final NUL.
#define FORWARD_LIFT_SIZE (MAX_SUPPORTED_CONTACTS * 4 + 3)

typedef struct
{
  // One bit per contact: down as far as the client is concerned, and
  // possibly down on the device.
  unsigned int down;
  unsigned int device_down;
  // Put down since the last commit, and changed at all by this client.
  unsigned int pending;
  unsigned int used;
  // Changes since the last commit.
  int changes;
} forwarded_t;

// Takes a line before it is forwarded, and once it has been. In between,
// device_down covers both the old and the new state, so that a signal at any
// point finds every contact that may be down.
void forward_before(forwarded_t* forwarded, const char* line);
void forward_after(forwarded_t* forwarded, const char* line);

// Writes the commands that lift everything that may be down and returns
// their length, 0 if there is nothing to lift. Not for lifting just in case:
// up to Android 13, a lift out of nowhere can cancel the touch of a real
// finger.
int forward_lift(const forwarded_t* forwarded, char* commands);

#endif
