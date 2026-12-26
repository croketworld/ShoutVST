#include "crkwshout/Texts.h"

#include <doctest/doctest.h>

#include <string>

using namespace crkwshout;

TEST_CASE("Every text exists in both languages")
{
    for (int i = 0; i < static_cast<int>(TextId::Count); ++i) {
        CAPTURE(i);
        CHECK_FALSE(std::string(text(static_cast<TextId>(i), Language::Spanish)).empty());
        CHECK_FALSE(std::string(text(static_cast<TextId>(i), Language::English)).empty());
    }
    for (int i = 1; i <= static_cast<int>(StreamError::NetworkTooSlow); ++i) {
        CAPTURE(i);
        CHECK(std::string(text(static_cast<StreamError>(i), Language::Spanish)) != text(static_cast<StreamError>(i), Language::English));
    }
}

TEST_CASE("The texts are in their place")
{
    CHECK(std::string(text(TextId::ReportProblem, Language::English)) == "Report a problem");
    CHECK(std::string(text(TextId::TitleRejected, Language::Spanish)) == "El servidor no ha aceptado el título.");
    CHECK(std::string(text(StreamError::PortInvalid, Language::English)) == "The port must be a number between 1 and 65535.");
    CHECK(std::string(text(StreamError::NetworkTooSlow, Language::Spanish)) == "La red va demasiado lenta para esta calidad.");
}

TEST_CASE("The language comes from its code")
{
    for (const char* name : {"es", "es-ES", "es_ES.UTF-8", "ES-mx"}) CHECK(languageFor(name) == Language::Spanish);
    for (const char* name : {"", "e", "en-GB", "est", "fr"}) CHECK(languageFor(name) == Language::English);
}

TEST_CASE("The status line says what matters")
{
    StreamStatus status;
    CHECK(describe(status, Language::Spanish) == "Sin conectar");
    status.error = StreamError::ConnectionLost;
    CHECK(describe(status, Language::Spanish) == "Se ha perdido la conexión.");
    status = {StreamState::Live, StreamError::None, 0, false};
    CHECK(describe(status, Language::English) == "Live");
    status.state = StreamState::Reconnecting;
    CHECK(describe(status, Language::Spanish) == "Se ha cortado la emisión. Volviendo a conectar…");
    status.state = StreamState::Live;
    status.lostFrames = 5;
    status.titleRejected = true;
    CHECK(describe(status, Language::English) == "Live. Part of the audio was lost. The server did not accept the title.");
}
