#pragma once

#include <CZ/Louvre/LClient.h>
#include <string>

using namespace CZ;

class Client final : public LClient
{
public:
    using LClient::LClient;

    // Its name on D-Bus, once it has told Heaven that it has menus
    std::string dbusId;
};
