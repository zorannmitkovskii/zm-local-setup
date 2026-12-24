# Response headers for ivyevents.mk, www and the vendor subdomains (IVA-5.3).
# add_header is not inherited by a location that has its own add_header, so
# every such location includes this file again.
#
# HSTS starts short (1 day, this host only). Raise to 31536000 after a week
# without trouble; add includeSubDomains only when every subdomain is HTTPS.
#
# Frames: the invitation preview in the editor frames a page of the same
# origin, so SAMEORIGIN lets it through. frame-ancestors (which new browsers
# obey in place of X-Frame-Options) also lets the main site and the vendor
# subdomains frame one another.
add_header Strict-Transport-Security "max-age=86400" always;
add_header X-Content-Type-Options "nosniff" always;
add_header Referrer-Policy "strict-origin-when-cross-origin" always;
add_header X-Frame-Options "SAMEORIGIN" always;
add_header Content-Security-Policy "frame-ancestors 'self' https://ivyevents.mk https://*.ivyevents.mk" always;
add_header X-Request-Id $request_id always;
