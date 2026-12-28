.pragma library

// Jeder Bildschirm hat seine eigene Ansicht. Wer auf einem etwas auswählt, hält den Countdown auf allen an.
const stops = [];

function register(stop) { stops.push(stop); }
function stopAll() { stops.forEach(stop => stop()); }
