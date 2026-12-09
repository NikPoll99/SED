#pragma once

// Configure a local access sequence before building the sketch.
// Valid button-duration codes are 1, 2, or 3. A zero first entry disables
// access until a local sequence is configured.
const int my_password[MAX_PASSWORD_LENGTH] = {
  0, -1, -1, -1, -1, -1, -1, -1, -1, -1
};
