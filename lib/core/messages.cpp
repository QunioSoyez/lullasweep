#include "messages.h"

// Positive-vibes messages for the loadout card.
// - Plain ASCII only: no emoji or curly quotes (the card font can't draw them).
// - Keep each one short: it must fit in 4 lines of 22 characters (the tests check this).
// - Add, remove or reorder freely; MESSAGE_COUNT updates itself.
const char* const MESSAGES[] = {
    "Lets spread some positive vibes!!",
    "+1 Self-Revive: you've got this",
    "Fully plated. Go get 'em",
    "Circle's closing? You're already in it",
    "UAV online: good vibes detected nearby",
    "Loadout secured. So is your awesome",
    "You won today's Gulag. Keep going",
    "Squad wiped? Redeploy and smile",
    "Your vibe is a whole killstreak",
    "Buy station special: one free confidence",
    "Kindness is the best perk slot",
    "Downed but never out",
    "Today's mission: be you. Easy win",
    "Heartbeat sensor says: you're amazing",
    "Ping! Someone is proud of you",
    "Armor up, hydrate, and shine",
    "Rotate to the safe zone: take a deep breath",
    "Contract complete: being awesome",
    "Teammate tip: you're doing great",
    "Supply drop: extra patience and joy",
    "Even the gas can't stop your sparkle",
    "Revive your squad with a smile",
    "Clutch energy only today",
    "Your laugh is the best sound in the lobby",
    "Not every match is a win. You still rock",
    "Take a break. The drop zone will wait",
    "Aim high today. You've got the shot",
    "Stay pink, stay positive",
    "GG to you for showing up today",
    "High ground secured: good mood unlocked",
    "You're the MVP of this desk",
    "Last squad standing: you and your good heart",
};

const size_t MESSAGE_COUNT = sizeof(MESSAGES) / sizeof(MESSAGES[0]);
