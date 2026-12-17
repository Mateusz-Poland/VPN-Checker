/*
    Include "a_vpn_checker.inc"
    by MrHan aka Mateusz
*/

#if defined _a_vpn_checker_included
    #endinput
#endif
#define _a_vpn_checker_included

#include <a_samp>

#define VPN_REQUEST_VAR "a_vpn_checker_request"

static vpnRequestId;

forward VPNChecker_OnHttpResponse(requestid, response_code, data[]);

stock VPNChecker_CheckPlayer(playerid)
{
    if (!IsPlayerConnected(playerid) || IsPlayerNPC(playerid)) return 0;
    if (GetPVarInt(playerid, VPN_REQUEST_VAR)) return 0;

    new ip[16], url[96];
    if (GetPlayerIp(playerid, ip, sizeof(ip)) <= 0 ||
        ip[0] == EOS || strcmp(ip, "127.0.0.1") == 0) return 0;

    format(url, sizeof(url), "proxycheck.io/v2/%s?vpn=1&short=1", ip);

    // SA-MP clears player variables when the player disconnects.
    if (++vpnRequestId == 0) ++vpnRequestId;
    SetPVarInt(playerid, VPN_REQUEST_VAR, vpnRequestId);
    if (HTTP(vpnRequestId, HTTP_GET, url, "", "VPNChecker_OnHttpResponse")) return 1;

    DeletePVar(playerid, VPN_REQUEST_VAR);
    printf("[VPN] Could not start lookup for player %d.", playerid);
    return 0;
}

static stock bool:VPNChecker_HasField(const data[], const key[], const value[])
{
    new pos = strfind(data, key);
    if (pos == -1) return false;

    pos += strlen(key);
    while (data[pos] > EOS && data[pos] <= ' ') pos++;
    if (data[pos] != ':') return false;
    pos++;
    while (data[pos] > EOS && data[pos] <= ' ') pos++;
    return strfind(data, value, false, pos) == pos;
}

public VPNChecker_OnHttpResponse(requestid, response_code, data[])
{
    for (new playerid = 0; playerid < MAX_PLAYERS; playerid++)
    {
        if (!IsPlayerConnected(playerid) ||
            GetPVarInt(playerid, VPN_REQUEST_VAR) != requestid) continue;

        DeletePVar(playerid, VPN_REQUEST_VAR);

        if (response_code != 200 ||
            (!VPNChecker_HasField(data, "\"status\"", "\"ok\"") &&
             !VPNChecker_HasField(data, "\"status\"", "\"warning\"")))
        {
            printf("[VPN] Lookup failed for player %d (response code %d).", playerid, response_code);
        }
        else if (VPNChecker_HasField(data, "\"proxy\"", "\"yes\""))
        {
            new name[MAX_PLAYER_NAME + 1], ip[16];
            GetPlayerName(playerid, name, sizeof(name));
            GetPlayerIp(playerid, ip, sizeof(ip));
            printf("[VPN] %s[%d] uses a proxy or VPN: %s.", name, playerid, ip);
        }
        break;
    }
    return 1;
}
