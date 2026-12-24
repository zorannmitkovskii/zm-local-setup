# Edge nginx на IvyEvents (контејнер `ivy-nginx`) — IVA-5

Состојба: **23.12.2026**. На серверот ништо не е сменето. Папката `live/` е точна копија од она што работи; папката `proposed/` е предлог што чека твое „да“.

## 1. Што има во оваа папка

| Патека | Што е |
|---|---|
| `live/conf.d/default.conf` | Точна копија (ист sha256) од `/opt/ivy-events/infra/nginx/conf.d/default.conf` на серверот. Единствената датотека што ја пишуваме ние. |
| `live/nginx.conf` | `/etc/nginx/nginx.conf` од image-от `nginx:latest` (1.29.4). Не е монтирана, доаѓа со image-от. |
| `live/nginx-T.txt` | Целиот излез од `nginx -T` (заедно со `mime.types`), за споредба со една команда. |
| `proposed/conf.d/default.conf` | Предлог: затворен Keycloak админ, заглавија, граници (IVA-5.2, 5.3, 5.4). |
| `proposed/conf.d/snippets/*.inc` | Делови што предлогот ги вклучува со `include`. Завршуваат на `.inc` намерно: `nginx.conf` вчитува само `conf.d/*.conf`. |

Во конфигурацијата нема тајни (нема basic-auth, токени ни клучеви); сертификатите се само патеки до `/etc/letsencrypt`.

## 2. Како конфигурацијата стигнува до контејнерот

Од `docker inspect ivy-nginx` (само читање):

| На серверот | Во контејнерот | Режим |
|---|---|---|
| `/opt/ivy-events/infra/nginx/conf.d` | `/etc/nginx/conf.d` | само читање |
| `/opt/ivy-events/infra/certbot/conf` | `/etc/letsencrypt` | само читање |
| `/opt/ivy-events/infra/certbot/www` | `/var/www/certbot` | само читање |

- Контејнерот е од compose проектот `infra`, датотека `/opt/ivy-events/infra/docker-compose-nginx.yml` (таа датотека не е во ниеден repo). Image: `nginx:latest`, пуштен на 19.06.2026, без рестарти.
- Монтирана е цела папка, па нова или сменета датотека во `conf.d` се гледа веднаш во контејнерот. Важи дури по `nginx -s reload`.
- Во `conf.d` на серверот има и стари копии (`default.conf.bak...`). Не се вчитуваат, затоа што не завршуваат на `.conf`.

Проверка дека repo и серверот се исти (треба да не испише ништо):

```bash
ssh -i ~/.ssh/zm-key root@134.209.235.144 'docker exec ivy-nginx nginx -T 2>/dev/null' | diff - ops/nginx/live/nginx-T.txt
```

## 3. Што најдов во живата конфигурација

- **`auth.ivyevents.mk` го пропушта целиот Keycloak.** `/admin/` и `/realms/master/` се отворени за интернет (проверено однадвор: 302 кон админ конзолата и 200).
- **Backend-от самиот го користи јавниот адрес за админ повици.** Во дневникот на nginx се гледаат повици од `172.18.0.1` (Docker мрежата) до `/admin/realms/event-app/...`, `/realms/master/protocol/openid-connect/token` и `/realms/zm-services/...`. Ако `/admin/` се затвори за сите, backend-от ќе престане да управува со корисници. Затоа предлогот ги затвора тие патеки само за повици однадвор.
- **`X-Real-IP $remote_addr`** е поставен на 5 од 6 места со `proxy_pass`. Недостига само на `location = /env.js`. За IAM (и преку `api.`, и преку `iam.`) е поставен, значи IVA-3 може да го чита и денес.
- **`X-Forwarded-For`** насекаде е `$proxy_add_x_forwarded_for`: она што го пратил клиентот останува, а вистинската адреса се додава најдесно. Првата вредност во заглавието може да ја измисли клиентот; сигурна е само последната, или `X-Real-IP`.
- **Заглавија.** Backend-от и Keycloak веќе праќаат HSTS (1 година), `nosniff` и `X-Frame-Options`. Главниот сајт `ivyevents.mk` не праќа ниту едно. `iam.` нема HSTS. `Referrer-Policy` има само Keycloak.
- **Нема `limit_req`** никаде.
- **`client_max_body_size`** е 100M за целиот главен сајт и за целото API; за `auth.` и `iam.` е стандардниот 1M.
- **Дневници.** Docker дневникот на `ivy-nginx` е 1,2 GB и нема ротација; `api_debug.log` во контејнерот е 39 MB и расте од јануари. Тоа е во IVA-6 (документ `C:\Saas\Docs\ivyevents\IVA-6.1-merenje-memorija.md`).

## 4. Разлика: живо → предлог

| Тема | Живо | Предлог |
|---|---|---|
| Keycloak (`auth.`) | `location /` → сè | Однадвор само `/realms/event-app/`, `/resources/`, `/robots.txt`, `/favicon.ico`. Сè друго 404. Од самиот сервер (backend, SSH тунел) сè работи како досега. |
| HSTS | само од backend и Keycloak | и на `ivyevents.mk`, поддомените и `iam.`: `max-age=86400` (1 ден, без `includeSubDomains`) за почеток. На `api.` и `auth.` останува 1 година, како досега. |
| `nosniff`, `Referrer-Policy` | делумно | на сите четири домени, и на одговорите што ги дава самиот nginx (404, 413, 429). |
| Рамки | `DENY` на api/iam, ништо на главниот сајт | Главен сајт и поддомени: `X-Frame-Options: SAMEORIGIN` + `Content-Security-Policy: frame-ancestors 'self' https://ivyevents.mk https://*.ivyevents.mk`. `api.` и `iam.`: `DENY` (исто како досега). `auth.`: го остава Keycloak. |
| Граници | нема | Четири зони по IP, одговор 429 (види подолу). Повици од самиот сервер не се бројат. |
| Големина на барање | 100M насекаде на сајтот и API | 2M стандардно; 100M само на патеките за прикачување. |
| `X-Real-IP` | 5 од 6 | на сите, преку `snippets/proxy-headers.inc`. |
| `ssl_protocols` | недостига на `api.` | исто на сите блокови (TLS 1.2 и 1.3). |

### Зошто рамките нема да го скршат прегледот

Проверено во кодот на FE: постојат само две `<iframe>`. Прегледот на покана (`TemplatePreviewDialog.vue`) вчитува страница од истиот домен, па `SAMEORIGIN` ја пушта. Прегледот на e-mail шаблон користи `srcdoc`, на него заглавието не важи. `frame-ancestors` дополнително дозволува главниот сајт и vendor поддомените да се вградуваат меѓу себе. На `auth.` nginx не додава ништо, затоа што апликацијата ја вчитува одјавата на Keycloak во скриена рамка.

### Граници (IVA-5.4)

| Зона | Каде | Брзина | Наеднаш | Што се брои |
|---|---|---|---|---|
| `ivy_auth` (тесна) | `iam.ivyevents.mk/public/*` и истите патеки преку `api.` (најава, регистрација, кодови, ресет на лозинка) | 60 во минута | 30 | само барања што праќаат нешто (не GET и не OPTIONS) |
| `ivy_kc` | `auth.ivyevents.mk/realms/event-app/*` (Google најава, обновување токен, одјава) | 10 во секунда | 40 | сè |
| `ivy_public` (широка) | `api.ivyevents.mk/public/*` и `/v1/api/public/*` (RSVP, линк за гости, hub, регистрација, мени, прашања до добавувачи) | 30 во секунда | 150 | само барања што праќаат нешто |
| `ivy_upload` (широка) | `/v1/api/public/contributions` (слики од гости) и `/public/media/upload` | 20 во секунда | 200 | само барања што праќаат нешто |

Читањето (отворање покана, слики, галерија) не е ограничено воопшто: цела сала гости на една Wi-Fi адреса може да отвора слободно. IAM има и своја граница во апликацијата; оваа е надворешна ограда.

Одговорот 429 на `api.` и `iam.` е JSON со `Access-Control-Allow-Origin`, за да може апликацијата да го прочита.

### Патеки за прикачување (100M)

Извадени од контролерите на backend-от што примаат `MultipartFile` (прочитано на 23.12):

```
/v1/api/public/contributions                      слики од гости
/public/media/upload                              медиумска библиотека
/v1/api/crm/agency/site/images
/v1/api/crm/agency/site/projects/{id}/media
/v1/api/content/images
/v1/api/admin/email-templates  и  /{id}/upload
/v1/api/events/full  и  /full/{id}
/v1/api/invitation-images/(hero|our-story|collage)/{eventId}
/v1/api/invitation-templates  и  /{id}
/v1/api/our-stories  и  /{id}  и  /{id}/image
/v1/api/events/{id}/guests/import/(preview|confirm|errors.xlsx)
/v1/api/inquiries/{id}/messages
/v1/api/vendor-portal/media
```

**Внимавај:** нова патека за прикачување во backend-от бара ред во `default.conf`, инаку датотеки над 2 MB ќе добијат 413. Не проверив дали некое обично JSON барање (не прикачување) е поголемо од 2 MB; ако по примената се појави 413 во `api_error.log`, крени го `client_max_body_size 2m` во блокот `api.` на `10m`.

### Што Keycloak бара однадвор

Прочитано од FE (`keycloakClient.js`, `googleOAuth.js`, `tokenRefresh.js`, `auth.service.js`), сè е во realm-от `event-app`:

- `/realms/event-app/protocol/openid-connect/auth` (Google најава со `kc_idp_hint=google`)
- `/realms/event-app/protocol/openid-connect/token` (размена на код и обновување токен)
- `/realms/event-app/protocol/openid-connect/logout`
- `/realms/event-app/protocol/openid-connect/certs` (го чита backend-от)
- `/realms/event-app/broker/google/login` и `/endpoint` (кон Google и назад)
- `/realms/event-app/login-actions/...` (страници на Keycloak во Google текот)
- `/resources/...` (CSS и JS на тие страници)

Најавата со лозинка не оди преку Keycloak во прелистувачот, туку преку `iam.ivyevents.mk/public/users/login`.

## 5. Што проверив, а што не

Проверено локално, во привремен контејнер со истите датотеки и лажен upstream (не на серверот):

- `nginx -t` поминува и за `live/` и за `proposed/` (локално nginx 1.31.6; на серверот е 1.29.4).
- Однадвор: `/admin/`, `/realms/master/`, `/realms/zm-services/`, `/metrics`, `/` на `auth.` враќаат 404, и со `..` во патеката. `/realms/event-app/...` и `/resources/...` враќаат 200.
- Од „внатрешна“ адреса: `/admin/realms/...` и `/realms/master/...` враќаат 200 и не се бројат во границите.
- Сите 22 патеки и методи за прикачување примаат 3 MB; `/v1/api/events`, `/public/guests`, `iam./public/users/login` и главниот сајт враќаат 413 за 3 MB.
- 60 најави наеднаш од една адреса: 34 поминаа, 26 добија 429 со CORS заглавие. OPTIONS и GET не се бројат.
- Заглавијата излегуваат по еднаш (копијата од апликацијата се крие).

**Не е проверено:** вистинска најава, Google најава и обновување токен преку вистинскиот Keycloak. Тоа може само на серверот, по примената (точка 8).

## 6. Примена (само со твое „да“, во мирен термин)

Ги пишува и ги пушта човек; ниеден workflow не ги допира овие датотеки.

```bash
# 1. Од твојот компјутер: копирај го предлогот во привремена папка на серверот
scp -i ~/.ssh/zm-key -r ops/nginx/proposed/conf.d root@134.209.235.144:/root/iva5-conf.d

# 2. На серверот
ssh -i ~/.ssh/zm-key root@134.209.235.144
cd /opt/ivy-events/infra/nginx/conf.d

# 3. Копија од сегашната (името не завршува на .conf, па не се вчитува)
cp -p default.conf default.conf.bak-$(date +%F)-pred-iva5

# 4. Прво деловите, па главната датотека
mkdir -p snippets
cp /root/iva5-conf.d/snippets/*.inc snippets/
cp /root/iva5-conf.d/default.conf default.conf

# 5. Проверка. Ако не пишува "test is successful", ВЕДНАШ оди на враќање (точка 7).
docker exec ivy-nginx nginx -t

# 6. Вчитување без прекин на врските
docker exec ivy-nginx nginx -s reload

# 7. Дали има грешки
docker logs --since 2m ivy-nginx 2>&1 | grep -E "\[(emerg|alert|crit|error)\]"
```

Меѓу чекор 4 и 5 новата датотека е на диск, но nginx сè уште работи со старата. Не рестартирај го контејнерот во тој момент.

## 7. Враќање

```bash
cd /opt/ivy-events/infra/nginx/conf.d
cp -p default.conf.bak-<датум>-pred-iva5 default.conf
docker exec ivy-nginx nginx -t && docker exec ivy-nginx nginx -s reload
```

Папката `snippets/` може да остане; без `include` никој не ја чита. HSTS што прелистувачите веќе го запомниле за `ivyevents.mk` истекува за 1 ден и не пречи: сајтот и онака работи само преку HTTPS.

## 8. Рачни проби по примената

Отвори ги алатките на прелистувачот (Network) и гледај да нема 404, 413 ни 429.

1. **Најава со лозинка** на `https://ivyevents.mk`: повик до `iam.ivyevents.mk/public/users/login` враќа 200.
2. **Регистрација и код** (нов тест корисник): `register`, `verify-email`, `verify-email/resend`.
3. **Заборавена лозинка**: `password-reset/request` и `confirm`.
4. **Google најава**: копчето води на `auth.ivyevents.mk/realms/event-app/protocol/openid-connect/auth`, па на Google, па назад во апликацијата најавен.
5. **Обновување токен**: остани најавен подолго од траењето на токенот (или избриши го access токенот) и гледај `POST .../openid-connect/token` → 200.
6. **Одјава**, па повторна најава.
7. **Backend → Keycloak** (најважно): во админ делот отвори ја листата корисници и смени улога на тест корисник. Потоа на серверот: `docker logs --since 10m ivy-events-be 2>&1 | grep -iE "keycloak|401|403|404" | tail`. Не смее да има грешки кон `auth.ivyevents.mk`.
8. **RSVP од телефон на мобилна мрежа** (не Wi-Fi): отвори покана, одговори, смени го одговорот.
9. **Галерија од телефон**: прати 5–10 слики наеднаш како гостин, и една поголема од 2 MB.
10. **Прикачувања како организатор**: насловна слика на покана, увоз на гости од Excel, слика во „Нашата приказна“, медиумска библиотека.
11. **Преглед на покана** во уредувачот (рамката мора да се прикаже) и еден **vendor микросајт** на поддомен.
12. **Заглавија** на четирите домени:
    ```bash
    for h in ivyevents.mk api.ivyevents.mk/public/faq auth.ivyevents.mk/realms/event-app/.well-known/openid-configuration iam.ivyevents.mk/x; do
      echo "== $h"; curl -sI "https://$h" | grep -iE "strict-transport|x-content-type|referrer-policy|x-frame"; done
    ```
13. **Админот е затворен однадвор**: `curl -sI https://auth.ivyevents.mk/admin/` и `.../realms/master/` → `404`.
14. **Граница**: 50 погрешни најави една по друга од еден компјутер → по триесеттата `429`, не `503`.
15. **Админ конзолата преку тунел** (следната точка).

## 9. Админ конзолата на Keycloak преку SSH тунел

По примената `https://auth.ivyevents.mk/admin/` однадвор враќа 404. Влегуваш вака:

**Начин А (препорачан): SOCKS тунел и посебен прозорец на Chrome**

```powershell
# прозорец 1: тунелот (остави го отворен)
ssh -i $HOME\.ssh\zm-key -D 1080 -N root@134.209.235.144

# прозорец 2: Chrome со посебен профил што оди преку тунелот
& "C:\Program Files\Google\Chrome\Application\chrome.exe" --user-data-dir="$env:TEMP\kc-admin" --proxy-server="socks5://127.0.0.1:1080" https://auth.ivyevents.mk/admin/
```

Chrome оди преку серверот, па nginx го гледа повикот како да доаѓа од самиот сервер и го пушта. Адресата и сертификатот остануваат вистинските, па Keycloak не бара никаква промена. Кога ќе завршиш, затвори го тој прозорец и тунелот.

Ако сепак добиеш 404: `docker logs --tail 5 ivy-nginx` покажува од која адреса стигнал повикот. Таа треба да е `172.18.0.1` или `134.209.235.144`; ако е нешто трето, додај ја во блокот `geo $ivy_internal`.

**Начин Б (резервен): пренасочена порта**

1. Во `C:\Windows\System32\drivers\etc\hosts` (како администратор) додај: `127.0.0.1 auth.ivyevents.mk`
2. `ssh -i $HOME\.ssh\zm-key -L 443:127.0.0.1:443 -N root@134.209.235.144`
3. Отвори `https://auth.ivyevents.mk/admin/`.
4. На крај **избриши го редот од `hosts`**, инаку најавата на твојот компјутер нема да работи без тунелот.

## 10. Што останува надвор од овој предлог

- **Backend-от да зборува со Keycloak внатрешно** (`http://ivy-keycloak:8080` наместо `https://auth.ivyevents.mk` во `be.env`). Тогаш `/admin/` може да се затвори за сите без исклучок. Бара промена во `be.env` и проверка на issuer-от на токените; посебен тикет.
- **`X-Forwarded-For` да се презапише** со `$remote_addr` на работ (еден ред во `snippets/proxy-headers.inc`), за клиентот да не може да подметне адреса. Не го сменив, за да не се менува однесувањето на backend-от без проба.
- **`/actuator/health` на `api.ivyevents.mk`** е јавен (200); другите actuator патеки бараат најава (401). Ако не треба однадвор, може да се затвори со уште еден `location`.
- **Тест серверот** (`test.ivyevents.mk`, 138.68.65.94) има своја nginx конфигурација што не ја гледав.
- **CSP за апликацијата** е IVA-14; gzip и кеширање се IVA-16.
- Ботови постојано бараат `/.env`, `/.git/config`, `*.php` на `api.`; сите стигнуваат до backend-от. Може да се одбијат на работ во иднина.
