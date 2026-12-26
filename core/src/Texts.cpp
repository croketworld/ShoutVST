#include "crkwshout/Texts.h"

#include <array>

namespace crkwshout {
namespace {

struct Pair {
    const char* spanish;
    const char* english;
};

constexpr std::array<Pair, static_cast<std::size_t>(TextId::Count)> texts{{
    {"Conexión", "Connection"},
    {"Servidor", "Server"},
    {"Puerto", "Port"},
    {"Usuario", "User name"},
    {"Contraseña", "Password"},
    {"Punto de montaje", "Mount point"},
    {"Protocolo", "Protocol"},
    {"Sonido", "Audio"},
    {"Formato", "Format"},
    {"Calidad (kbit/s)", "Bitrate (kbit/s)"},
    {"Frecuencia (Hz)", "Sample rate (Hz)"},
    {"Datos de la emisión", "Stream details"},
    {"Nombre", "Name"},
    {"Web", "Website"},
    {"Género", "Genre"},
    {"Artista", "Artist"},
    {"Título", "Title"},
    {"Descripción", "Description"},
    {"Conectar", "Connect"},
    {"Desconectar", "Disconnect"},
    {"Lo que suena ahora", "Now playing"},
    {"Enviar título", "Send title"},
    {"Acerca de", "About"},
    {"Código fuente", "Source code"},
    {"Informar de un problema", "Report a problem"},
    {"Cerrar", "Close"},
    {"Versión", "Version"},
    {"Basado en ShoutVST, de Iunusov. Idea original: Gargaj.", "Based on ShoutVST, by Iunusov. Original idea: Gargaj."},
    {"La contraseña no se guarda en el proyecto.", "The password is not saved in the project."},
    {"Sin conectar", "Not connected"},
    {"Conectando…", "Connecting…"},
    {"En directo", "Live"},
    {"Terminando la emisión…", "Ending the broadcast…"},
    {"Se ha perdido parte del sonido.", "Part of the audio was lost."},
    {"El servidor no ha aceptado el título.", "The server did not accept the title."},
    {"Volver a conectar si se corta", "Reconnect if the connection drops"},
    {"Se ha cortado la emisión. Volviendo a conectar…", "The broadcast was cut. Reconnecting…"},
}};

constexpr std::array<Pair, 14> errors{{
    {"", ""},
    {"Escribe el servidor.", "Enter the server."},
    {"El puerto debe ser un número entre 1 y 65535.", "The port must be a number between 1 and 65535."},
    {"Escribe el punto de montaje.", "Enter the mount point."},
    {"Escribe la contraseña.", "Enter the password."},
    {"Esa calidad no vale para este formato y frecuencia.", "That bitrate does not work with this format and sample rate."},
    {"Esa frecuencia no vale. Las habituales son 44100 y 48000.", "That sample rate does not work. The usual ones are 44100 and 48000."},
    {"Este protocolo solo admite MP3.", "This protocol only accepts MP3."},
    {"No se ha podido preparar el sonido.", "The audio could not be prepared."},
    {"No se puede conectar. Revisa el servidor y el puerto.", "Cannot connect. Check the server and the port."},
    {"El servidor no acepta estos datos. Revisa el usuario, la contraseña y el punto de montaje.",
        "The server rejects these details. Check the user name, password and mount point."},
    {"El servidor no responde.", "The server does not answer."},
    {"Se ha perdido la conexión.", "The connection was lost."},
    {"La red va demasiado lenta para esta calidad.", "The network is too slow for this bitrate."},
}};
static_assert(errors.size() == static_cast<std::size_t>(StreamError::NetworkTooSlow) + 1);

const char* choose(const Pair& pair, Language language)
{
    return language == Language::Spanish ? pair.spanish : pair.english;
}

const char* stateText(StreamState state, Language language)
{
    switch (state) {
    case StreamState::Connecting: return text(TextId::Connecting, language);
    case StreamState::Live: return text(TextId::Live, language);
    case StreamState::Stopping: return text(TextId::Stopping, language);
    case StreamState::Reconnecting: return text(TextId::Reconnecting, language);
    default: return text(TextId::Stopped, language);
    }
}

} // namespace

const char* text(TextId id, Language language)
{
    return choose(texts.at(static_cast<std::size_t>(id)), language);
}

const char* text(StreamError error, Language language)
{
    return choose(errors.at(static_cast<std::size_t>(error)), language);
}

std::string describe(const StreamStatus& status, Language language)
{
    std::string line = stateText(status.state, language);
    if (status.state == StreamState::Stopped && status.error != StreamError::None) return text(status.error, language);
    if (status.state != StreamState::Live) return line;
    if (status.lostFrames > 0 || status.titleRejected) line.push_back('.');
    if (status.lostFrames > 0) line.append(" ").append(text(TextId::LostAudio, language));
    if (status.titleRejected) line.append(" ").append(text(TextId::TitleRejected, language));
    return line;
}

} // namespace crkwshout
