on run argv
    set vmID to item 1 of argv
    tell application "UTM"
        set guest to virtual machine id vmID
        if name of guest is not "Glacier OS Development" then error "Unexpected VM"
        if status of guest is not stopped then error "Shut down Debian first"
        set cfg to configuration of guest
        set network interfaces of cfg to {{index:0, mode:emulated, hardware:"virtio-net-pci", port forwards:{{host address:"127.0.0.1", host port:52222, guest port:22}}}}
        set qemu additional arguments of cfg to {{argument string:"-device"}, {argument string:"intel-hda"}, {argument string:"-device"}, {argument string:"hda-output,audiodev=audio0"}}
        update configuration guest with cfg
        return configuration of guest
    end tell
end run
