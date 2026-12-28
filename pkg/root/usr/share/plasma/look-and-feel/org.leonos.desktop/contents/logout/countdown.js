.pragma library

// Jeder Bildschirm hat seine eigene Ansicht. Wer auf einem etwas auswählt, hält den Countdown auf allen an.
const stops = new Map();

function register(screen, stop) { stops.set(screen, stop); }
function forget(screen) { stops.delete(screen); }
function stopAll() { stops.forEach(stop => stop()); }
