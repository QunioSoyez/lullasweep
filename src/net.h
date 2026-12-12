#pragma once

// Wi-Fi + clock, never blocking the animation.
// - Saved network: connects in the background. If it isn't up within 20 s (router down,
//   new router), the "LullaSweep-Setup" portal opens, and the saved network is retried
//   every 60 s while it's open (skipped while a phone is on the portal), so a router that
//   comes back reconnects on its own.
// - No saved network (first boot): the portal opens right away.
// - Lost Wi-Fi later: auto-reconnect; if it's still down after 20 s the portal opens too.
void netBegin();
void netLoop();                          // call every frame
bool netTime(int& hour24, int& minute);  // false until NTP has synced (year >= 2025)
