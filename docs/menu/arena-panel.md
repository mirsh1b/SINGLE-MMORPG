# Arena registrar UI adapter
 
Separate Godot Control for the real registration facility. Use present(data)
and show(); closing hides the window but never removes the actual ticket.
Signals queue_requested(), cancel_requested(), dismissed. show_error(text)
retains state, re-enables actions permitted by authoritative snapshot.

Snapshot: available, atRegistrar, staffName, actual rating {elo,wins,losses,
draws} projected to these top-level keys, queued, optional joinedTick and
currentTick (both native 10Hz values), optional match {phase (0 transfer,
1 active, 2 returning),opponentName,result}, canQueue, canCancel, message.
Only actual registration access can enable queue. Cancel needs real ticket;
no optimistic queue state, simulated opponents, timeout victory, Elo
arithmetic or fabricated waiting time. Native world handles matchmaking,
teleport, combat, result, persistence and returning. UI should close once
actual transfer begins if host requires gameplay focus.
 
Actual Godot headless and OpenGL graphical fixture checks: missing rating
renders —, registrar access, queue/cancel intents only, real tick-difference
display, actual match phase, close does not cancel. Example screenshots
marked test; not a completed match. Dependency menu_icons.png already
provided by MMO menu patch. No external assets.
