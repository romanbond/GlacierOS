on run argv
    set basePath to item 1 of argv
    set rootImage to POSIX file (basePath & "/media/disk.raw") as alias
    set seedImage to POSIX file (basePath & "/media/cidata.iso") as alias
    set exchangeFolder to POSIX file (basePath & "/share") as alias
    set vmName to "Glacier OS Development"
    tell application "UTM"
        if (count of (virtual machines whose name is vmName)) > 0 then error "VM name already exists"
        set guest to make new virtual machine with properties {backend:qemu, configuration:{name:vmName, architecture:"aarch64", machine:"virt", memory:16384, cpu cores:8, hypervisor:true, uefi:true, directory share mode:VirtFS, drives:{{source:rootImage, interface:VirtIO, raw:true}, {source:seedImage, interface:VirtIO, raw:true}}, network interfaces:{{mode:shared, hardware:"virtio-net-pci"}}, displays:{{hardware:"virtio-gpu-gl-pci", dynamic resolution:true, native resolution:true}}}}
        set targetID to id of guest
        update registry guest with {exchangeFolder}
        return targetID
    end tell
end run
