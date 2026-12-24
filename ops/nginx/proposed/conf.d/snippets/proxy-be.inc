# Backend upstream settings shared by every api.ivyevents.mk location.
include /etc/nginx/conf.d/snippets/proxy-headers.inc;
include /etc/nginx/conf.d/snippets/headers-api.inc;
# === Timeouts (important for mobile networks) ===
proxy_connect_timeout 5s;
proxy_send_timeout 300s;
proxy_read_timeout 300s;
client_body_timeout 300s;
