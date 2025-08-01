# bmd-plugin-test
Testing plugin API for BMD.

Test codes are intended to compile successfully, link to the BMD,
and work normally.

If this plugin encounters an error, some APIs have been broken.
I hope to detect errors as soon as possible.

## Setup

This plugin requires that the BMD is already installed.
Install and restart the BMD by the following procedures.

1. make
2. make install
3. service restart bmd

## Testing

1. Check the following message in the `/var/log/daemon.log` file.

    `bmd[7255]: load plugin test libbmdplugin_test.so`

   If you see this message, the test plugin is successfully linked.

2. Start a virtual machine.

   The whole VM configuration will be written in the `/tmp/test-plugin.log`.
   The message format is the same as the `bmdctl showconfig` output.
