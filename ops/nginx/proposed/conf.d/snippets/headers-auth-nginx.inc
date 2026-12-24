# auth.ivyevents.mk: Keycloak sets its own HSTS, nosniff, Referrer-Policy,
# X-Frame-Options and CSP on every page it serves (checked 23.12), and the app
# frames its logout page, so nginx leaves those answers alone. This file is
# only for the answers nginx gives itself (the 404 for closed paths, 429).
add_header Strict-Transport-Security "max-age=31536000; includeSubDomains" always;
add_header X-Content-Type-Options "nosniff" always;
add_header Referrer-Policy "no-referrer" always;
add_header X-Frame-Options "SAMEORIGIN" always;
add_header X-Request-Id $request_id always;
