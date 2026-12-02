-- Declarative Neptune OS manifest (evaluated by Trident)
return {
    os = "Neptune",
    arch = "x86_64",
    kernel = "neptune-kernel",
    servers = {
        -- Future Ring 3 servers: "vfs", "procfs", "linux-abi", "devmgr"
    },
    packages = {
        "hello",
    },
}
