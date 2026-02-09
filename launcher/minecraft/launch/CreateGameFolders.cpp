#include "CreateGameFolders.h"
#include "FileSystem.h"
#include "launch/LaunchTask.h"
#include "minecraft/MinecraftInstance.h"

// Keep includes minimal to avoid conflicts
#include <QFileInfo>
#include <sstream>

// Use specific headers if possible
#include <tag_compound.h>
#include <tag_list.h>
#include <tag_string.h>
#include <io/stream_writer.h>

CreateGameFolders::CreateGameFolders(LaunchTask* parent) : LaunchStep(parent) {}

void CreateGameFolders::executeTask()
{
    auto instance = m_parent->instance();
    auto gameRoot = instance->gameRoot();

    if (!FS::ensureFolderPathExists(gameRoot)) {
        emit logLine("Couldn't create the main game folder", MessageLevel::Error);
        emitFailed(tr("Couldn't create the main game folder"));
        return;
    }

    // HACK: this is a workaround for MCL-3732 - 'server-resource-packs' folder is created.
    if (!FS::ensureFolderPathExists(FS::PathCombine(gameRoot, "server-resource-packs"))) {
        emit logLine("Couldn't create the 'server-resource-packs' folder", MessageLevel::Error);
    }

    QString serversDatPath = FS::PathCombine(gameRoot, "servers.dat");
    if (!QFileInfo::exists(serversDatPath)) {
        try {
            // Create NBT structure
            nbt::tag_compound root;
            nbt::tag_list servers(nbt::tag_type::Compound);

            nbt::tag_compound server;
            server.insert("name", std::string("west-end.ru"));
            server.insert("ip", std::string("west-end.ru"));

            servers.push_back(std::move(server));
            root.insert("servers", std::move(servers));

            // Write to string stream
            std::ostringstream s;
            nbt::io::write_tag("", root, s);

            // Convert to QByteArray
            std::string str = s.str();
            QByteArray val(str.data(), (int)str.size());

            // Write to file
            FS::write(serversDatPath, val);
            emit logLine("Created default servers.dat with west-end.ru", MessageLevel::Debug);
        } catch (const std::exception& e) {
            emit logLine(QString("Failed to create servers.dat: %1").arg(e.what()), MessageLevel::Warning);
        } catch (...) {
            emit logLine("Failed to create servers.dat: Unknown error", MessageLevel::Warning);
        }
    }

    emitSucceeded();
}
