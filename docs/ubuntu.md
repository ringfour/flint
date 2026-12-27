# Optional Ubuntu package

`./images/build` uses the selected local Docker builder. It produces flint:24.04 and flint:26.04 from pinned Ubuntu images, plus flint-package containing /flint-mesa.deb. The stock Mesa package pins are 25.2.8-0ubuntu0.24.04.5 and 26.2.4-1ubuntu1~26.04.1 respectively. If repositories retire those versions, use matching archives and requalify. The compatibility build installs flint-mesa 26.3.3-3 under /opt/flint with one guest patch. To extract for ordinary APT use

```sh
id=$(docker create flint-package /unused)
docker cp "$id:/flint-mesa.deb" .
docker rm "$id"
# Inside the target ARM64 Ubuntu image with the file copied in
apt-get update && apt-get install -y ./flint-mesa.deb
```

Select the compatibility libraries only for accelerated containers. Replace the Fedora ICD path and add these environment values in Compose.

```yaml
VK_DRIVER_FILES: /opt/flint/share/vulkan/icd.d/virtio_icd.aarch64.json
__GLX_VENDOR_LIBRARY_NAME: flint
__EGL_VENDOR_LIBRARY_FILENAMES: /opt/flint/share/glvnd/egl_vendor.d/50_mesa.json
```

Keep distro defaults on native Linux. Other images are best effort. No registry is required for local outputs.
