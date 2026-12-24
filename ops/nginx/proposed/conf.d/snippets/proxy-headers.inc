# Headers every proxied location sends to the application (IVA-5).
# X-Real-IP is the address nginx itself saw; a client cannot set it. The IAM
# service reads it (IVA-3). X-Forwarded-For keeps what the client sent and adds
# the real address at the right end, exactly as the live config does.
proxy_http_version 1.1;
proxy_set_header Host $host;
proxy_set_header X-Real-IP $remote_addr;
proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
proxy_set_header X-Forwarded-Proto https;
proxy_set_header X-Forwarded-Host $host;
proxy_set_header X-Forwarded-Port 443;
proxy_set_header X-Request-Id $request_id;
