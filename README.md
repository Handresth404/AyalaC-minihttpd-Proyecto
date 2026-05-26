# MiniHTTPd

Servidor web HTTP/1.1 en C para servir archivos estáticos desde `www/`.

## Uso

Compilar:

```bash
make
```

Ejecutar:

```bash
./minihttpd
```

El servidor escucha en el puerto `8080`.

## Prueba rápida

```bash
curl -i http://localhost:8080/
curl -i http://localhost:8080/style.css
curl -i http://localhost:8080/heal.png
```

## Estructura


- `src/`: código fuente.
- `include/`: encabezados.
- `www/`: archivos públicos.

## Limpieza

```bash
make clean
```
