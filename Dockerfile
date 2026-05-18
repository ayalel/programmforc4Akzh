FROM httpd:2.4

LABEL org.opencontainers.image.title="apache-student"
LABEL org.opencontainers.image.description="Training Apache HTTPD image with a custom index page"
LABEL org.opencontainers.image.version="1.0"
LABEL org.opencontainers.image.authors="Student"

RUN sed -i 's/^Listen .*/Listen 8080/' /usr/local/apache2/conf/httpd.conf \
    && printf '\nServerName localhost\nAddDefaultCharset UTF-8\n' >> /usr/local/apache2/conf/httpd.conf

COPY index.html /usr/local/apache2/htdocs/index.html

EXPOSE 8080/tcp
