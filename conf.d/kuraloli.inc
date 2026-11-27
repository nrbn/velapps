# kuraloli.inc: the proxy to kuraloli-web, included by both servers in kuraloli.conf.
# Room for big uploads (admin audio) and Keycloak's big headers; https is passed on.

set $kuraloli_web http://kuraloli-web:80;

client_max_body_size    520m;          # episode audio from the admin
proxy_request_buffering off;
proxy_read_timeout      300s;
proxy_send_timeout      300s;
proxy_buffer_size       128k;          # Keycloak's headers and cookies
proxy_buffers           4 256k;
proxy_busy_buffers_size 256k;

location / {
    proxy_pass         $kuraloli_web;
    proxy_http_version 1.1;
    proxy_set_header   Upgrade           $http_upgrade;
    proxy_set_header   Connection        $connection_upgrade;
    proxy_set_header   Host              $host;
    proxy_set_header   X-Real-IP         $remote_addr;
    proxy_set_header   X-Forwarded-For   $proxy_add_x_forwarded_for;
    proxy_set_header   X-Forwarded-Proto https;
    proxy_set_header   X-Forwarded-Host  $host;
    proxy_set_header   X-Forwarded-Port  443;
}
