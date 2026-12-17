/*
				Include "a_vpn_checker.inc"
    				by MrHan aka Mateusz
*/

#if defined _a_vpn_checker_included
    #endinput
#endif
#define _a_vpn_checker_included

#include <a_samp>

#define VPNCHECKER_REQUEST_VAR "a_vpn_checker_request"

static VPNChecker_LastRequest;

forward VPNChecker_OnHttpResponse(requestid, response_code, data[]);

// Returns 1 if a request was started, or 0 if skipped or unsent.
stock VPNChecker_CheckPlayer(playerid)
{
    if (!IsPlayerConnected(playerid) || IsPlayerNPC(playerid))
    {
        return 0;
    }

    if (GetPVarInt(playerid, VPNCHECKER_REQUEST_VAR) != 0)
    {
        return 0;
    }

    new ip[16], url[96];

    if (GetPlayerIp(playerid, ip, sizeof(ip)) <= 0 ||
        ip[0] == EOS || strcmp(ip, "127.0.0.1") == 0)
    {
        return 0;
    }

    format(url, sizeof(url), "proxycheck.io/v2/%s?vpn=2&short=1", ip);

    // PVars are cleared on disconnect, even if the slot is reused.
    new requestid = ++VPNChecker_LastRequest;
    if (requestid == 0)
    {
        requestid = ++VPNChecker_LastRequest;
    }
    SetPVarInt(playerid, VPNCHECKER_REQUEST_VAR, requestid);

    if (!HTTP(requestid, HTTP_GET, url, "", "VPNChecker_OnHttpResponse"))
    {
        DeletePVar(playerid, VPNCHECKER_REQUEST_VAR);
        printf("[VPN] Could not start lookup for player %d.", playerid);
        return 0;
    }

    return 1;
}

// Matches a quoted field in the single-IP v2 short response.
static stock bool:VPNChecker_HasField(const data[], const key[], const value[])
{
    new position = 0;
    new key_length = strlen(key);

    while ((position = strfind(data, key, false, position)) != -1)
    {
        position += key_length;
        while (data[position] > EOS && data[position] <= ' ')
        {
            position++;
        }
        if (data[position] != ':')
        {
            if (data[position] == EOS)
            {
                return false;
            }
            continue;
        }

        position++;
        while (data[position] > EOS && data[position] <= ' ')
        {
            position++;
        }
        return strfind(data, value, false, position) == position;
    }

    return false;
}

public VPNChecker_OnHttpResponse(requestid, response_code, data[])
{
    new playerid = 0;
    while (playerid < MAX_PLAYERS)
    {
        if (IsPlayerConnected(playerid) &&
            GetPVarInt(playerid, VPNCHECKER_REQUEST_VAR) == requestid)
        {
            break;
        }
        playerid++;
    }

    if (playerid == MAX_PLAYERS)
    {
        return 1;
    }
    DeletePVar(playerid, VPNCHECKER_REQUEST_VAR);

    if (response_code != 200)
    {
        printf("[VPN] Lookup failed for player %d (response code %d).",
            playerid, response_code);
        return 1;
    }

    if (!VPNChecker_HasField(data, "\"status\"", "\"ok\"") &&
        !VPNChecker_HasField(data, "\"status\"", "\"warning\""))
    {
        printf("[VPN] API returned no usable result for player %d.", playerid);
        return 1;
    }

    if (VPNChecker_HasField(data, "\"proxy\"", "\"yes\""))
    {
        new name[MAX_PLAYER_NAME + 1], ip[16];
        GetPlayerName(playerid, name, sizeof(name));
        GetPlayerIp(playerid, ip, sizeof(ip));
        printf("[VPN] %s[%d] uses VPN: %s.", name, playerid, ip);
    }
    else if (!VPNChecker_HasField(data, "\"proxy\"", "\"no\""))
    {
        printf("[VPN] API returned no VPN verdict for player %d.", playerid);
    }

    return 1;
}
