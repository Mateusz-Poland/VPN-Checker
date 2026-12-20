Include for SA-MP on Pawn. When a player connects, it checks their IPv4 address via proxycheck.io.

If the service detects a proxy or VPN, a log entry will appear in the console. The decision to allow the player in remains with the game mod.

Installation
Copy a_vpn_checker.inc to the pawno/include folder.
Include the file and call VPNChecker_CheckPlayer(playerid) in OnPlayerConnect.
Recompile the game mod and start the server. The server needs access to proxycheck.io via HTTP.


public OnPlayerConnect(playerid)
{
     VPNChecker_StartCheck(playerid);
     return 1;
}

public OnVPNCheckResult(playerid, bool:used)
{
     if (used)
     {
          // kick, ban, message to admins, etc.
     }
     return 1;
}

If OnPlayerConnect is already in the mod, add a call to the existing callback. The include uses standard SA-MP functions and works without additional plugins.

Check result
Example entry when a proxy or VPN is detected.

[VPN] PlayerName[7] uses a proxy or VPN: 203.0.113.44.
If the service returns a negative result, include n
