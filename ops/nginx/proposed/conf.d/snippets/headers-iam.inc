# Response headers for iam.ivyevents.mk (IVA-5.3). The IAM service sends
# nosniff and X-Frame-Options: DENY but no HSTS; HSTS starts short here.
add_header Strict-Transport-Security "max-age=86400" always;
add_header X-Content-Type-Options "nosniff" always;
add_header Referrer-Policy "strict-origin-when-cross-origin" always;
add_header X-Frame-Options "DENY" always;
