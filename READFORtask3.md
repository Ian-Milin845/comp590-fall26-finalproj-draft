```bash
git clone -b chore/release-dockerfile git@github.com:Ian-Milin845/LibreSprite-Backup-Shared.git --recurse-submodules

cd LibreSprite-Backup-Shared/

podman build -t libresprite-release:outline-fx .

podman run --rm --entrypoint tar libresprite-release:outline-fx   -cf - -C /opt libresprite | tar -xf - -C /tmp

/tmp/libresprite/bin/libresprite
```
