#!/usr/bin/env bash
# Startet GUI (4174) + Schutzserver (4175) + HTTPS-Tunnel davor und
# schreibt den privaten Link nach TUNNEL_LINK.txt (0600, nur lokal).
# Reihenfolge: Pinggy (SSH, ohne Konto) -> localhost.run (SSH, ohne
# Konto) -> Cloudflare Quick Tunnel (ohne Konto) -> ngrok (braucht
# vorhandenen Authtoken). Externe Tests laufen ueber den echten Link.
# Der Tunnel zeigt nur auf den Schutzserver (Port 4175), nie direkt
# auf die GUI und nie auf Desktop/Dateisystem.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
cd "$HERE"
export NO_PROXY="127.0.0.1,localhost" no_proxy="127.0.0.1,localhost"
PA="${HTTPS_PROXY#http://}"; PA="${PA#socks5h://}"

TOKEN="$(cat .tunnel_token 2>/dev/null || python3 -c 'import secrets; print(secrets.token_hex(24))')"
printf '%s\n' "$TOKEN" > .tunnel_token && chmod 600 .tunnel_token

curl -s --noproxy '*' -o /dev/null --max-time 3 http://127.0.0.1:4174/ || setsid -f python3 gui_server.py </dev/null >>/tmp/asylheim-gui.log 2>&1
curl -s --noproxy '*' -o /dev/null --max-time 3 http://127.0.0.1:4175/ || setsid -f python3 tunnel_proxy.py </dev/null >>/tmp/asylheim-proxy.log 2>&1
for i in $(seq 1 15); do
    curl -s --noproxy '*' -o /dev/null --max-time 3 http://127.0.0.1:4174/ && curl -s --noproxy '*' -o /dev/null --max-time 3 http://127.0.0.1:4175/ && break
    sleep 1
done
echo "lokal: GUI=$(curl -s --noproxy '*' -o /dev/null -w '%{http_code}' --max-time 3 http://127.0.0.1:4174/) Schutz=$(curl -s --noproxy '*' -o /dev/null -w '%{http_code}' --max-time 3 http://127.0.0.1:4175/) (403 = Sperre ok)"

URL="" KIND=""
test_link() { # $1=URL $2=kind ; 0 = GUI erreicht
    local U="$1" K="$2"
    local c1 c2 c3
    c1="$(curl -s -o /dev/null -w '%{http_code}' --max-time 20 "$U/")"
    curl -s -c /tmp/asylheim-cookies.txt -o /dev/null -w '%{http_code}' --max-time 20 "$U/?k=$TOKEN" >/tmp/asylheim-c2.txt
    c2="$(cat /tmp/asylheim-c2.txt)"
    c3="$(curl -s -b /tmp/asylheim-cookies.txt --max-time 20 "$U/" -o /tmp/asylheim-ext.html -w '%{http_code}')"
    if grep -q 'Asylheim – RenderWare-Werkzeug' /tmp/asylheim-ext.html && [ "$c1" = 403 ] && [ "$c2" = 302 ] && [ "$c3" = 200 ]; then
        echo "extern ($K): ohne Schluessel HTTP $c1, mit Schluessel HTTP $c2, GUI HTTP $c3 -> OK"
        return 0
    fi
    echo "extern ($K): ohne=$c1 mit=$c2 GUI=$c3 -> nein"
    return 1
}
finish() { # $1=kind
    KIND="$1"; URL="$2"
    {
        echo "Privater GUI-Link (Schluessel gehoert dazu, nicht weitergeben):"
        echo "$URL/?k=$TOKEN"
        echo "Art: $KIND"
        echo "Gestartet: $(date -u +%Y-%m-%dT%H:%M:%SZ)"
        echo "Gueltig: solange GUI, Schutzserver und Tunnel laufen (kein festes Ablaufdatum; Neustart = neuer Link)."
    } > TUNNEL_LINK.txt
    chmod 600 TUNNEL_LINK.txt
    echo "OK: $KIND"
    echo "Link: $URL/?k=<schluessel>  (voller Link in gui/TUNNEL_LINK.txt)"
}

ssh_try() { # $1=log $2=regex $3...=ssh-args ; setzt SSHURL
    local LOG="$1" RX="$2"; shift 2
    : > "$LOG"
    local EXTRA=()
    [ -n "$PA" ] && EXTRA=(-o "ProxyCommand=nc -X connect -x $PA %h %p")
    setsid -f ssh -T -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null \
        -o ConnectTimeout=20 -o ServerAliveInterval=30 -o ExitOnForwardFailure=yes \
        "${EXTRA[@]}" "$@" </dev/null >>"$LOG" 2>&1
    for i in $(seq 1 30); do
        SSHURL="$(grep -oE "$RX" "$LOG" 2>/dev/null | head -1)"
        [ -n "$SSHURL" ] && return 0
        sleep 1
    done
    return 1
}

echo "=== Versuch Pinggy (ohne Konto) ==="
SSHURL=""
if ssh_try /tmp/asylheim-pinggy.log 'https://[a-z0-9.-]+\.(free\.pinggy\.net|run\.pinggy-free\.link)' -p 443 -R 0:127.0.0.1:4175 a@a.pinggy.io; then
    test_link "$SSHURL" "Pinggy" && finish "HTTPS-Tunnel ueber Pinggy (SSH, ohne Konto, zufaellige Adresse + Schluessel-Sperre)" "$SSHURL" && exit 0
    pkill -f 'a.pinggy.io' 2>/dev/null; sleep 1
else tail -3 /tmp/asylheim-pinggy.log; fi

echo "=== Versuch localhost.run (ohne Konto) ==="
SSHURL=""
if ssh_try /tmp/asylheim-ssh.log 'https://[a-z0-9]{6,}\.(loca\.lt|localhost\.run)' -p 22 -R 80:127.0.0.1:4175 nokey@localhost.run; then
    test_link "$SSHURL" "localhost.run" && finish "HTTPS-Tunnel ueber localhost.run (SSH, ohne Konto, zufaellige Adresse + Schluessel-Sperre)" "$SSHURL" && exit 0
    pkill -f 'nokey@localhost.run' 2>/dev/null; sleep 1
else tail -3 /tmp/asylheim-ssh.log; fi

echo "=== Versuch Cloudflare Quick Tunnel (ohne Konto) ==="
if command -v cloudflared >/dev/null 2>&1; then
    for proto in "" "--protocol http2"; do
        : > /tmp/asylheim-tunnel.log
        setsid -f cloudflared tunnel --url http://127.0.0.1:4175 --no-autoupdate $proto </dev/null >>/tmp/asylheim-tunnel.log 2>&1
        CFURL=""
        for i in $(seq 1 25); do
            CFURL="$(grep -oE 'https://[a-z0-9-]+\.trycloudflare\.com' /tmp/asylheim-tunnel.log 2>/dev/null | grep -v '^https://api\.' | head -1)"
            [ -n "$CFURL" ] && break
            sleep 1
        done
        if [ -n "$CFURL" ] && test_link "$CFURL" "Cloudflare"; then
            finish "Cloudflare Quick Tunnel (HTTPS, ohne Konto, zufaellige Adresse + Schluessel-Sperre)" "$CFURL" && exit 0
        fi
        pkill -f 'cloudflared tunnel' 2>/dev/null; sleep 1
    done
    tail -3 /tmp/asylheim-tunnel.log
fi

echo "=== Versuch ngrok (nur mit vorhandenem Authtoken) ==="
if command -v ngrok >/dev/null 2>&1; then
    : > /tmp/asylheim-ngrok.log
    setsid -f ngrok http http://127.0.0.1:4175 --log /tmp/asylheim-ngrok.log </dev/null >>/tmp/asylheim-ngrok.log 2>&1
    NGURL=""
    for i in $(seq 1 20); do
        NGURL="$(curl -s --noproxy '*' --max-time 3 http://127.0.0.1:4040/api/tunnels 2>/dev/null | grep -oE 'https://[a-z0-9.-]+\.ngrok[a-z.-]*' | head -1)"
        [ -n "$NGURL" ] && break
        sleep 1
    done
    if [ -n "$NGURL" ]; then
        sed -i "s#test_link \"\$SSHURL\"#test_link \"\$NGURL\"#" /dev/null 2>/dev/null || true
        if curl -s -H 'ngrok-skip-browser-warning: 1' -o /dev/null -w '%{http_code}' --max-time 20 "$NGURL/" | grep -q 403; then
            finish "ngrok Tunnel (HTTPS, zufaellige Adresse + Schluessel-Sperre)" "$NGURL" && exit 0
        fi
    fi
    grep -E 'ERR_NGROK_[0-9]+' /tmp/asylheim-ngrok.log | tail -1
    pkill -f 'ngrok http' 2>/dev/null
fi

echo "TUNNEL_FEHLGESCHLAGEN"
exit 1
