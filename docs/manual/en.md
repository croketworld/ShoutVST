---
title: CrkwShout
subtitle: User manual · version 0.0.1
lang: en-GB
---

# What it does

CrkwShout streams the sound of your audio software over the internet. It is a VST® 3 effect for 64-bit Windows: the sound passes through it unchanged and, at the same time, goes to an Icecast or SHOUTcast server. Anyone who wants to listen connects to that server.

# Installing

Copy the whole `CrkwShout.vst3` folder to `C:\Program Files\Common Files\VST3`. Then scan for new plug-ins in your audio software and add CrkwShout as an effect on the master track.

To remove it, close your audio software and delete that folder.

# Going live

![The window before connecting](../images/ventana-en.png)

1. Fill in **Connection** with the details your server gave you.
2. In **Audio**, choose the format, sample rate and bitrate.
3. If you like, fill in **Stream details**: this is what your listeners see.
4. Click **Connect**.

When you see **Live** at the bottom, you are on air. The settings cannot be changed in the meantime. To finish, click **Disconnect**.

![The window during a broadcast](../images/directo-en.png)

# Changing the title while live

Type in **Now playing** and click **Send title**. The broadcast does not stop.

# If the broadcast is cut

Tick **Reconnect if the connection drops** before going live and CrkwShout will try by itself, first after 2 seconds and then with longer waits, of up to 30 seconds. Meanwhile you will see **Reconnecting…**. Whatever plays during that time is not broadcast.

It keeps trying until it succeeds or you click **Disconnect**. It stops earlier if the server rejects your details several times in a row. If the first connection fails, it is not repeated: check the message.

The box is not ticked at first, and it is saved with the project.

# The fields

| Field | What to enter |
| --- | --- |
| Server | The server's address, without `http://` |
| Port | A number between 1 and 65535. The usual one is 8000 |
| User name | In Icecast it is usually `source` |
| Password | The broadcasting one, not the administrator's |
| Mount point | The name of your stream on the server, such as `/live` |
| Protocol | The type of server |
| Format | Every server accepts MP3 |
| Sample rate | 44100 or 48000 unless you are asked for another |
| Bitrate | Higher sounds better but needs a faster network |

The list of bitrates changes with the format and the sample rate: it only shows the ones that work.

The other settings are saved with your audio project.

**The password is not saved in the project.** You have to enter it each time you open it. That way you do not share it by accident when you give the project to someone else.

# Messages

| Message | What to do |
| --- | --- |
| Enter the server, the mount point or the password. | That detail is missing |
| The port must be a number between 1 and 65535. | Correct it. If you do not know it, try 8000 |
| That bitrate does not work with this format and sample rate. | Choose another one from the list |
| That sample rate does not work. | Choose 44100 or 48000 |
| The audio could not be prepared. | Try another format, bitrate or sample rate |
| Cannot connect. Check the server and the port. | Check both, and that the server is running |
| The server rejects these details | Check the user name, password and mount point. It also happens if someone else is already live on that mount point |
| The server does not answer. | Wait a little and connect again |
| The connection was lost. | Click **Connect** again, or tick **Reconnect if the connection drops** to have it done for you |
| The network is too slow for this bitrate. | Choose a lower bitrate |
| This protocol only accepts MP3. | Change the format to MP3 |
| Part of the audio was lost. | Your listeners missed a piece. Your project is not affected |
| The server did not accept the title. | The broadcast goes on. Try sending it again |

# Who can find your broadcast

CrkwShout asks the server to list your broadcast in the public directories, and you cannot change this from the window. If you do not want it listed, ask whoever runs the server to turn it off.

# Security

The connection to the server is not encrypted. Broadcast from a network you trust and do not use a password you have elsewhere.

# Help

Click **About** to see the version, the source code and the credits. From there, **Report a problem** opens the page where you can tell us about it. Do not put passwords in the message.

![About CrkwShout](../images/acerca-en.png)

CrkwShout is based on ShoutVST, by Iunusov, and on the original idea by Gargaj. GPL-3.0 licence. VST is a registered trademark of Steinberg Media Technologies GmbH.
