#pragma once

#include "Vanguard/Core/Base.h"
#include "Vanguard/Core/Asset.h"
#include <vector>

namespace Vanguard::core
{
    class AssetLoader
    {
    public:
        virtual ~AssetLoader() = default;

        virtual bool CanLoad(const std::string& extension) const = 0;
        virtual Ref<Asset> Load(const std::string& path) = 0;
        virtual void Reload(Ref<Asset> asset, const std::string& path) { /* Optional */ }
    };
}
