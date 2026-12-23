# Compact MMO menu • real-data panels
 
Godot Control child of hud.ui. Toolbar at x1099,y153 below minimap,
172×119, six original 32px icons, does not overlap current HP, region label,
chat or 1–4/Q/E/M controls. Buttons emit action_requested(key), keys
character, inventory, guild, leaderboard, map, arena. U routes character /
inventory to authoritative character/equipment UI, map and arena to actual
world services. Guild and leaderboard call open_panel internally, plus emit
route; host may refresh data. Panel closes on Escape or X, dismissed signal.
has_open_panel() and set_blocked(value) let host suppress gameplay clicks or
hide toolbar while full-screen other modes open. No gameplay key handlers.

present(snapshot) expects:
- leaders: Array of actual {id,name,job,level,xp,elo?,matches?,wins?,losses?,
  draws?,gearScore?,guild?,isPlayer?}, playerId, availability dictionary. UI sorts level
  descending, then XP descending, then stable ID ascending; 9 per page.
  Elo tab requires real matches. Rating without match fields is allowed only
  if snapshot explicitly supplies elo_available=true. An unplayed initial
  rating is not a leaderboard entry. Count is actual received rows, not
  fabricated online or rank. Guild name only from actual row data. Gear Score is a separate actual native Ledger::gear_score(owner) field only; rank by descending gearScore then ID, not level/XP/Elo, absent is — and 0 is valid for an actual empty equipment set.
- guild: {available,id,name,role,memberCount,members[],canRegister,canJoin,
  canInvite,canKick,canPromote,canLeave,availableGuilds[],inviteCandidates[],
  message}. Missing or unavailable logic displays disabled actions, no
  generated roster or role. Members have id,name,job,level,role; registry
  rows id,name,memberCount. Invite candidates real id/name. When enabled
  guild_requested(action,payload) sends register{name}, join{guildId},
  invite/kick/promote{memberId}, leave{guildId}. Kick/leave confirmations;
  only authority can change membership/permissions. No fake tax/Elo.
- menu availability arena defaults false, other external routes can be
  disabled by backend. Guild/leaderboard info panel may open safely before
  backend connection; mutations remain disabled.

Original menu art: tools/menu/menu_art.py. Headless/GUI Godot tests verify
external routes, real input row sort/paging, exclusion of no-match Elo,
unavailable guild actions and request-only register signal. Screenshots are
clearly labelled fixture, not actual world stats. Main integration U.
