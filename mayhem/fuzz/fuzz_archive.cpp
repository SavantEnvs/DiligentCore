// Device object archive deserialization through the public IArchiverFactory API:
// PrintArchiveContent, RemoveDeviceData and MergeArchives on the input archive.
#include <cstdint>
#include "ArchiverFactory.h"
#include "ArchiverFactoryLoader.h"
#include "DataBlobImpl.hpp"
#include "RefCntAutoPtr.hpp"
#include "fuzz_common.hpp"
using namespace Diligent;

static IArchiverFactory* Factory;

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    fuzz::Init();
    Factory = GetArchiverFactory();
    Factory->SetMessageCallback(fuzz::QuietCallback);
    Factory->SetBreakOnError(false);
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    auto pBlob = DataBlobImpl::Create(size, data);
    Factory->PrintArchiveContent(pBlob);
    {
        RefCntAutoPtr<IDataBlob> pOut;
        Factory->RemoveDeviceData(pBlob, ARCHIVE_DEVICE_DATA_FLAG_VULKAN, &pOut);
    }
    {
        const IDataBlob*         Srcs[] = {pBlob, pBlob};
        RefCntAutoPtr<IDataBlob> pOut;
        Factory->MergeArchives(Srcs, 2, &pOut);
    }
    return 0;
}
