# velapps

The VPS's front door, and the velapps.com landing page.

One nginx ([jonasal/nginx-certbot](https://github.com/JonasAlfredsson/docker-nginx-certbot)) owns ports 80/443 and the Let's Encrypt certificates, and sends each domain on:

| Domain | Goes to | Config |
|---|---|---|
| velapps.com, www | the static site in `site/` (landing page, privacy, support) | `conf.d/velapps.conf` |
| kuraloli.velapps.com | `kuraloli-web:80`, the kuraloli stack in `/opt/kuraloli` | `conf.d/kuraloli.conf` |
| kuraloli.com | the same, for old app versions, until the domain is let go | `conf.d/kuraloli-old.conf` |
| middagstilbud.velapps.com | `middagstilbud-api:8001`, the stack in `/opt/middagstilbud` (only `/api/`, no Swagger) | `conf.d/middagstilbud.conf` |

Every app is its own Docker Compose stack with no public ports. It joins the external network `edge`, and nginx looks the app up when a request comes. So an app deploys on its own (`git pull && docker compose … up -d --build` in its folder) without touching this stack or the other apps. If an app is down, only its domain answers 502.

Pages the app stores link to:

- Middagstilbud: privacy `https://velapps.com/middagstilbud/personvern/`, support `https://velapps.com/middagstilbud/`
- Kural Oli: privacy `https://kuraloli.velapps.com/privacy`, support `https://kuraloli.velapps.com/support`

AdMob's `app-ads.txt` (Kural Oli's ads) is `site/app-ads.txt`. It is served at `https://velapps.com/app-ads.txt` and, by `conf.d/kuraloli.inc`, at `https://kuraloli.velapps.com/app-ads.txt` and `https://kuraloli.com/app-ads.txt`, so AdMob finds it whichever of them the store listing names as the developer website. To change it, edit the file and `git pull`. A change in `kuraloli.inc` needs a reload.

## First time

```
docker network create edge                 # once per VPS (skip if it exists)
sudo mkdir -p /opt/velapps && sudo chown $USER /opt/velapps
git clone <repo> /opt/velapps && cd /opt/velapps
cp .env.example .env                       # CERTBOT_EMAIL
docker compose up -d                       # nothing else may hold 80/443 (see «Moving from kuraloli's nginx»)
docker compose logs -f nginx               # certbot gets a certificate per server block
```

Each domain needs a DNS A record pointing to the VPS before nginx starts. Otherwise certbot fails for that domain, and you run `docker compose restart nginx` once DNS is in place.

## Changes

- **Page or text in `site/`**: `git pull`. Files are served straight from the folder, so no restart is needed.
- **Routing in `conf.d/`**: `git pull && docker compose exec nginx nginx -t && docker compose exec nginx nginx -s reload`. There is no downtime.
- **New domain**: add a file with one server block with its own `ssl_certificate` paths under `/etc/letsencrypt/live/<domain>/`, add the DNS record, then `docker compose restart nginx` to get the certificate.
- **Let kuraloli.com go**: delete `conf.d/kuraloli-old.conf`, then reload. Its own file, because certbot puts every `server_name` in a file into each of that file's certificates.

`*.conf` files in `conf.d/` are read by nginx and by certbot. `kuraloli.inc` is only included from `kuraloli.conf` and `kuraloli-old.conf`.

## Moving from kuraloli's nginx (once, November 2026)

Until now kuraloli's own nginx held 80/443. Kuraloli gives the ports up in the same commit that moves it to kuraloli.velapps.com. The move takes one or two minutes of downtime:

```
# 0. Before: /opt/middagstilbud running (docs/USAGE.md there), DNS for every domain above in place
# 1. kuraloli: build first, then switch; its nginx comes back without ports, as kuraloli-web
cd /opt/kuraloli && git pull
docker compose -f docker-compose.prod.yml build
docker compose -f docker-compose.prod.yml up -d
# 2. the front door takes 80/443 and gets the certificates
cd /opt/velapps && docker compose up -d && docker compose logs -f nginx
# 3. check
curl -sI https://velapps.com | head -1
curl -sI https://kuraloli.velapps.com | head -1
curl -s  https://middagstilbud.velapps.com/api/v1/health
```

After that, for kuraloli:

1. **Keycloak.** The realm already exists, so `kural-realm.json` is not imported again. Add the new redirect addresses to the realm that is running:
   ```
   docker exec kural-keycloak bash -c '
     K=/opt/keycloak/bin/kcadm.sh
     $K config credentials --server http://localhost:8080/auth --realm master --user "$KC_BOOTSTRAP_ADMIN_USERNAME" --password "$KC_BOOTSTRAP_ADMIN_PASSWORD" &&
     ID=$($K get clients -r kural -q clientId=kural-app --fields id --format csv --noquotes) &&
     $K update clients/$ID -r kural -s '"'"'redirectUris=["http://localhost:5173/*","http://localhost:4173/*","https://kuraloli.velapps.com/*","https://kuraloli.velapps.com","https://kuraloli.velapps.com/","https://kuraloli.com/*","https://kuraloli.com","https://kuraloli.com/","com.velapps.kuraloli://callback"]'"'"''
   ```
   Or use the admin console: `https://kuraloli.velapps.com/auth/admin`, then Clients, then kural-app, then Valid redirect URIs.
2. **Google Cloud Console** (the OAuth client): add the authorised redirect URI `https://kuraloli.velapps.com/auth/realms/kural/broker/google/endpoint`.
3. **Apple Developer** (Services ID `com.velapps.kuraloli.signin`): add the domain `kuraloli.velapps.com` and the return URL `https://kuraloli.velapps.com/auth/realms/kural/broker/apple/endpoint`.
4. **New app versions** (Android and iOS) with the new domain, for App Links and Universal Links. In Play Console and App Store Connect, change the privacy and support URLs to the ones above.
5. Logged-in users sign in once more, because the token issuer changed.
6. Later, delete the old certificate volume: `docker volume rm kural_prod_letsencrypt_data`.

**Going back** if something fails: `cd /opt/velapps && docker compose down`, then in `/opt/kuraloli` run `git checkout <previous commit>` and `docker compose -f docker-compose.prod.yml up -d --build`.
