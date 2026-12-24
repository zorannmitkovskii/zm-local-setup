# Response headers for api.ivyevents.mk (IVA-5.3). The backend already sends
# HSTS (one year, includeSubDomains), nosniff and X-Frame-Options: DENY; the
# values here are the same, so nothing gets weaker. They are set by nginx so
# that its own answers (429, 413, 502) carry them too; the server block hides the
# upstream copies (proxy_hide_header) so that no header arrives twice.
add_header Strict-Transport-Security "max-age=31536000; includeSubDomains" always;
add_header X-Content-Type-Options "nosniff" always;
add_header Referrer-Policy "strict-origin-when-cross-origin" always;
add_header X-Frame-Options "DENY" always;
add_header X-Request-Id $request_id always;
