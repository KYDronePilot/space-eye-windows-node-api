{
    "targets": [
        {
            "target_name": "idesktopwallpaper",
            "cflags!": [
                "-fno-exceptions"
            ],
            "cflags_cc!": [
                "-fno-exceptions"
            ],
            "sources": [
                "cpp/main.cpp",
                "cpp/idesktopwallpaper.cpp",
                "cpp/startuptask.cpp",
                "cpp/storereview.cpp"
            ],
            "include_dirs": [
                "<!@(node -p \"require('node-addon-api').include\")"
            ],
            "libraries": [
                "runtimeobject.lib"
            ],
            "dependencies": [
                "<!(node -p \"require('node-addon-api').gyp\")"
            ],
            "defines": [
                "NAPI_DISABLE_CPP_EXCEPTIONS",
                "NAPI_VERSION=4"
            ],
            "configurations": {
                "Release": {
                    "msvs_settings": {
                        "VCLinkerTool": {
                            "OptimizeReferences": 2,
                            "EnableCOMDATFolding": 2
                        }
                    }
                }
            }
        }
    ]
}
