# Contribuir

## Modelo de ramas

- `main`: solo versiones estables y etiquetadas.
- `dev`: integracion continua de features y fixes.
- `feat/<scope>`: nuevas funcionalidades.
- `fix/<scope>`: correcciones de bugs.
- `docs/<scope>`: documentacion.
- `refactor/<scope>`: cambios internos sin cambiar comportamiento.
- `chore/<scope>`: build, dependencias, tooling.

Flujo:

```bash
git checkout dev
git pull
git checkout -b feat/nombre-corto
# trabajar
git add ...
git commit -m "feat(scope): descripcion"
git checkout dev
git merge --no-ff feat/nombre-corto
```

Para publicar:

```bash
git checkout main
git merge --no-ff dev
git tag -a v1.2.0 -m "MiPanel v1.2.0"
```

No se hace commit directo a `main`. `dev` solo recibe merges de ramas `feat/`, `fix/`, `docs/`, `refactor/` o `chore/`.

## Commits

Se usa [Conventional Commits](https://www.conventionalcommits.org/):

```
<tipo>(<scope>): <descripcion en imperativo>
```

Tipos: `feat`, `fix`, `docs`, `refactor`, `test`, `build`, `ci`, `chore`, `perf`.

Ejemplos:

```
feat(weather): add 3-day forecast
fix(gif): compose transparency and disposal correctly
fix(web): buffer uploads in PSRAM
docs(readme): describe VSYNC synchronization
```

- Mensajes en ingles o espanol, pero consistentes.
- Un commit = un cambio logico.
- No mezclar refactors grandes con fixes.

## Build y pruebas

```bash
pio run
pio run -t upload
```

Antes de abrir/mergear una rama:

1. Compila sin errores.
2. Prueba en la placa si afecta a UI, WiFi, imagenes o display.
3. Actualiza `CHANGELOG.md` si el cambio es visible.
4. Para bugs, anade una nota en `docs/fixes/` explicando causa y solucion.

## Estilo

- C++17/Arduino, 2 espacios, sin tabs.
- Nombres en `snake_case` para funciones y variables, `PascalCase` para tipos.
- Mantener la UI en ASCII (las fuentes Montserrat no traen acentos latinos).
- No subir `.pio/`, binarios, capturas temporales ni credenciales.
- La configuracion de usuario va en `/config.json` (LittleFS), no en el repo.

## Releases

- Versionado SemVer (`MAJOR.MINOR.PATCH`).
- `CHANGELOG.md` con formato Keep a Changelog.
- Tag anotado `vX.Y.Z` en `main`.
- Las ramas `feat/` y `fix/` no se borran hasta que el cambio este en `main`.
