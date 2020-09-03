#pragma once

// This hook can be used to forget what ensures we've seen already.
// Otherwise we will break on each ensure only once.
void AngelscriptForgetSeenEnsures();
