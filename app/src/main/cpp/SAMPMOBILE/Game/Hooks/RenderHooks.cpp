#include "HookDomains.h"
#include "../Hooks.h"
#include "../Patches.h"
#include "../Game.h"
#include "../Camera.h"
#include "../Object.h"
#include "../ObjectUVAnim.h"
#include "../PerfDiag.h"
#include "../PlayerPed.h"
#include "../Util.h"
#include "../Engine/PatchRegistry.h"
#include "../Engine/Symbols.h"
#include "../../Addr.h"
#include "../../Net/NetGame.h"
#include "../../Net/GangZonePool.h"
#include "../../Net/TextDrawPool.h"
#include "../../Net/VehiclePool.h"
#include "../../Client.h"
#include "../../Settings.h"
#include <Memory.h>
#include <SA.h>
#include <spdlog/spdlog.h>
#include <EGL/egl.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <array>
#include <cstring>
#include <fstream>
#include <vector>
#include <strings.h>

DECL_HOOK(void, CRadar_ClearBlip, int32_t nIndex)
{
	uintptr_t dwRetAddr = 0;
	GET_LR(dwRetAddr);

	if ((uint16_t)nIndex > 249)
	{
		spdlog::warn("Invalid blip ID ({}). Called from 0x{:X}", nIndex, dwRetAddr);
		return;
	}

	return CRadar_ClearBlip(nIndex);
}

DECL_HOOK(sa::CPlayerInfo *, GetPlayerInfoForThisPlayerPed, sa::CPed *ped)
{
	if (!WORLD_PLAYERS || !ped) return nullptr;

	for (int i = 0; i < PLAYER_PED_SLOTS; i++)
	{
		if (WORLD_PLAYERS[i].m_pPed == ped)
		{
			return &WORLD_PLAYERS[i];
		}
	}

	return nullptr;
}

DECL_HOOK(uintptr_t *, RQCommand_rqSetAlphaTest, uintptr_t *result)
{
	if (result) {
		*result += 8;
	}
	return result;
}

DECL_HOOK(int, CWorld_FindPlayerSlotWithPedPointer, sa::CPed *pPlayersPed)
{
	if (!WORLD_PLAYERS || !pPlayersPed) return -1;

	for (int i = 0; i < PLAYER_PED_SLOTS; ++i)
	{
		if (WORLD_PLAYERS[i].m_pPed == pPlayersPed)
		{
			return i;
		}
	}
	return -1;
}

std::atomic<int> g_lastObjectModel{-1};

namespace {
// Normal mode applies the targeted Rainbow diffuse correction; other modes are A/B tests.
// RGBA diagnostics use local game data only, not an embedded copy of the PC texture.
int s_rainbowTestMode = 0;
RwTexture* s_rainbowRgba = nullptr;
uint32_t s_rainbowLogged = 0;

uint16_t readLE16(const uint8_t* p) {
    return static_cast<uint16_t>(p[0] | (static_cast<uint16_t>(p[1]) << 8));
}
uint32_t readLE32(const uint8_t* p) {
    return static_cast<uint32_t>(readLE16(p)) | (static_cast<uint32_t>(readLE16(p + 2)) << 16);
}

RwTexture* createRainbowRgba()
{
    if (!Client::gameDir() || !*Client::gameDir()) return nullptr;
    const std::string base = std::string(Client::gameDir()) + "/texdb/samp/samp";
    std::ifstream index(base + ".txt");
    std::string line;
    int row = 0, match = -1;
    while (std::getline(index, line)) {
        if (line.empty() || line[0] != '"') continue;
        if (line.compare(0, 13, "\"ws_gayflag1\"") == 0 &&
            line.find("affiliate=") == std::string::npos) {
            match = row;
            break;
        }
        if (++row > 100000) return nullptr;
    }
    if (match < 0) return nullptr;
    std::ifstream toc(base + ".etc.toc", std::ios::binary);
    std::ifstream dat(base + ".etc.dat", std::ios::binary | std::ios::ate);
    if (!toc || !dat) return nullptr;
    const auto fileSize = dat.tellg();
    uint8_t offsets[8]{};
    toc.seekg(static_cast<std::streamoff>(match + 1) * 4);
    if (!toc.read(reinterpret_cast<char*>(offsets), sizeof(offsets))) return nullptr;
    const uint32_t start = readLE32(offsets), end = readLE32(offsets + 4);
    if (fileSize < 0 || end <= start || end - start > 65536 ||
        static_cast<uint64_t>(end) > static_cast<uint64_t>(fileSize)) return nullptr;
    std::vector<uint8_t> record(end - start);
    dat.seekg(start);
    if (!dat.read(reinterpret_cast<char*>(record.data()), record.size()) || record.size() < 16) return nullptr;
    constexpr size_t width = 64, height = 128, mip0Bytes = width * height * 2;
    // Verified v2.10 TextureListing::GetRLESegSize: RGBA4444 is 4 bytes,
    // not 2. The high height bit marks a complete mip chain.
    // The record length at +8 includes the 4-byte RLE escape field at +12.
    // Verified from the installed SAMP ETC record: 13176 = 13188 - 12.
    if (readLE16(record.data()+2) != 0x8033 || readLE16(record.data()+4) != width ||
        readLE16(record.data()+6) != (height | 0x8000) ||
        readLE32(record.data()+8) != record.size()-12 ||
        readLE32(record.data()+12) > 255) {
        spdlog::warn("RAINBOWTEST invalid ETC header: format=0x{:X} w={} h=0x{:X} length={} record={} escape={}",
            readLE16(record.data()+2),readLE16(record.data()+4),readLE16(record.data()+6),
            readLE32(record.data()+8),record.size(),readLE32(record.data()+12));
        return nullptr;
    }
    constexpr size_t fullBytes = 21846, paddedBytes = 21848;
    const uint8_t escape = static_cast<uint8_t>(readLE32(record.data()+12));
    std::vector<uint8_t> decoded;
    decoded.reserve(paddedBytes);
    for (size_t pos=16; pos<record.size();) {
        size_t copies=1;
        if (record[pos] == escape) {
            if (record.size()-pos < 6) return nullptr;
            copies=record[pos+1]; pos+=2;
        }
        if (record.size()-pos < 4 || copies > (paddedBytes-decoded.size())/4) return nullptr;
        for (size_t i=0; i<copies; ++i) decoded.insert(decoded.end(),record.begin()+pos,record.begin()+pos+4);
        pos+=4;
    }
    if (decoded.size()!=paddedBytes || decoded[fullBytes] || decoded[fullBytes+1]) return nullptr;
    auto* image = RwImageCreate(width,height,32);
    if (!image) return nullptr;
    RwImageAllocatePixels(image);
    if (!image->cpPixels || image->stride < static_cast<int>(width*4)) {
        RwImageDestroy(image); return nullptr;
    }
    for (size_t y=0; y<height; ++y) {
        auto* dst=image->cpPixels+y*image->stride;
        for (size_t x=0; x<width; ++x) {
            const uint16_t v=readLE16(decoded.data()+2*(y*width+x));
            dst[4*x+0]=((v>>12)&15)*17;
            dst[4*x+1]=((v>>8)&15)*17;
            dst[4*x+2]=((v>>4)&15)*17;
            dst[4*x+3]=(v&15)*17;
        }
    }
    // Explicit 8888 + no mipmaps, isolating packed-format/mip upload.
    // Never call RwTextureRasterGenerateMipmaps on this engine.
    auto* raster=RwRasterCreate(width,height,32,rwRASTERFORMAT8888|rwRASTERTYPETEXTURE);
    if (!raster || !RwRasterSetFromImage(raster,image)) {
        if (raster) RwRasterDestroy(raster);
        RwImageDestroy(image); return nullptr;
    }
    RwImageDestroy(image);
    auto* texture=RwTextureCreate(raster);
    if (!texture) { RwRasterDestroy(raster); return nullptr; }
    eng::fn::RwTextureSetName(texture,"rainbow_diag_rgba");
    RwTextureSetFilterModeMacro(texture,rwFILTERLINEAR);
    RwTextureSetAddressingMacro(texture,rwTEXTUREADDRESSWRAP);
    spdlog::info("RAINBOWTEST RGBA8888 uploaded {}x{} source={} decoded={}",width,height,record.size(),decoded.size());
    return texture;
}

struct RainbowRenderProbe {
    struct GeometryBackup { RpGeometry* geometry; RwUInt32 flags; };
    struct MaterialBackup { RpMaterial* material; RwTexture* texture; float diffuse; };
    std::array<GeometryBackup,16> geometries{};
    std::array<MaterialBackup,32> materials{};
    size_t geometryCount=0, materialCount=0;
    int model=-1, mode=0;
    bool log=false;

    static RpAtomic* visit(RpAtomic* a, void* data) {
        auto& self=*static_cast<RainbowRenderProbe*>(data);
        if (!a || *reinterpret_cast<uint8_t*>(a)!=1 || !a->geometry) return a;
        auto* g=a->geometry;
        if (self.log) {
            spdlog::info("RAINBOWDRAW model={} flags=0x{:08X} verts={} prelit={} materials={} mode={}",
                self.model,g->flags,g->numVertices,g->preLitLum!=nullptr,g->matList.numMaterials,self.mode);
        }
        if (!g->matList.materials || g->matList.numMaterials<1 || g->matList.numMaterials>32) return a;
        bool target=false;
        for (int i=0;i<g->matList.numMaterials;++i) {
            auto* m=g->matList.materials[i];
            if (!m) continue;
            auto* tex=m->texture; auto* raster=tex?tex->raster:nullptr;
            const bool rainbowTexture=tex && strncasecmp(tex->name,"ws_gayflag1",sizeof(tex->name))==0;
            if (self.log) {
                const std::string name=tex?std::string(tex->name,strnlen(tex->name,sizeof(tex->name))):"<none>";
                spdlog::info("RAINBOWDRAW slot={} tex={} raster={}x{} depth={} format=0x{:02X} filter=0x{:X} rgba={},{},{},{} ambient={} diffuse={}",
                    i,name,raster?raster->width:0,raster?raster->height:0,raster?raster->depth:0,
                    raster?raster->cFormat:0,tex?tex->filterAddressing:0,m->color.red,m->color.green,m->color.blue,m->color.alpha,m->surfaceProps.ambient,m->surfaceProps.diffuse);
            }
            // Normal rendering corrects only the known stock Rainbow texture.
            // Diagnostic modes retain the single-material missing-texture fallback.
            if (!rainbowTexture && !(self.mode!=0 && !tex && g->matList.numMaterials==1)) continue;
            target=true;
            const bool replaceTexture=(self.mode&2) && s_rainbowRgba;
            const bool fixDiffuse=(self.mode==0 || (self.mode&4)) && m->surfaceProps.diffuse==0.0f;
            // A/B testing on v2.10 confirmed diffuse=1 restores the original
            // texture; no RGBA conversion or global lighting change is needed.
            if ((replaceTexture || fixDiffuse) && self.materialCount<self.materials.size() &&
                std::none_of(self.materials.begin(),self.materials.begin()+self.materialCount,[m](const auto& b){return b.material==m;})) {
                self.materials[self.materialCount++]={m,tex,m->surfaceProps.diffuse};
                if (replaceTexture) m->texture=s_rainbowRgba;
                if (fixDiffuse) m->surfaceProps.diffuse=1.0f;
                if (self.log) spdlog::info("{} model={} diffuse={} texture={}",
                    self.mode==0?"RAINBOWFIX":"RAINBOWTEST",self.model,m->surfaceProps.diffuse,m->texture?m->texture->name:"<none>");
            }
        }
        if (target && (self.mode&1) && self.geometryCount<self.geometries.size() &&
            std::none_of(self.geometries.begin(),self.geometries.begin()+self.geometryCount,[g](const auto& b){return b.geometry==g;})) {
            self.geometries[self.geometryCount++]={g,g->flags};
            g->flags &= ~static_cast<RwUInt32>(rpGEOMETRYLIGHT);
        }
        return a;
    }

    explicit RainbowRenderProbe(sa::CEntity* entity) {
        if (!entity || !entity->m_pRwObject || entity->m_nModelIndex<18835 || entity->m_nModelIndex>18842) return;
        model=entity->m_nModelIndex;mode=s_rainbowTestMode;
        const uint32_t bit=1u<<(model-18835);
        log=(s_rainbowLogged&bit)==0;
        // The stock-texture correction must run on every draw, not only the first log.
        if (log) {
            s_rainbowLogged|=bit;
            auto* obj=CObject::FindByGtaEntity(entity);
            int id=-1;
            if (pNetGame && pNetGame->GetObjectPool()) {
                auto found=pNetGame->GetObjectPool()->FindIDFromGtaPtr(entity);
                if (found!=INVALID_OBJECT_ID) id=found;
            }
            spdlog::info("RAINBOWDRAW object={} model={} overrides={}",id,model,obj&&obj->m_bHasCustomObjectMaterial);
        }
        ForEachObjectAtomic(entity->m_pRwObject,visit,this);
    }
    ~RainbowRenderProbe() {
        while (materialCount) {const auto& b=materials[--materialCount];b.material->texture=b.texture;b.material->surfaceProps.diffuse=b.diffuse;}
        while (geometryCount) {const auto& b=geometries[--geometryCount];b.geometry->flags=b.flags;}
    }
};
}

bool Hooks::setRainbowRenderTest(int mode)
{
    if (mode<0 || mode>7) return false;
    if ((mode&2) && !s_rainbowRgba) {
        s_rainbowRgba=createRainbowRgba();
        if (!s_rainbowRgba) {spdlog::warn("RAINBOWTEST RGBA creation failed; mode unchanged");return false;}
    }
    s_rainbowTestMode=mode;
    s_rainbowLogged=0;
    if (!(mode&2) && s_rainbowRgba) {RwTextureDestroy(s_rainbowRgba);s_rainbowRgba=nullptr;}
    spdlog::info("RAINBOWTEST mode={}",mode);
    return true;
}

DECL_HOOK(int32_t, CObject_Render, sa::CObject *_this)
{
	if (_this)
	{
		g_lastObjectModel.store(_this->m_nModelIndex, std::memory_order_relaxed);
		++perfdiag::g_counters.objRenderCalls;
	}

	// object material (covers both CObjectPool objects and CPlayerPed attached objects in O(1);
	// skip unordered_map lookup completely when zero objects in session use custom materials!)
	CObject *pObject = nullptr;
	if (_this && CObject::HasAnyCustomMaterialObjects() && !IsEntityPlaceable(_this))
	{
		pObject = CObject::FindByGtaEntity(_this);
		if (pObject && pObject->m_bHasCustomObjectMaterial)
		{
			pObject->TryChangeToCustomObjectMaterial();
		}
		else
		{
			pObject = nullptr;
		}
	}

	int32_t result;
	{
		RainbowRenderProbe rainbow(_this);
		result = CObject_Render(_this);
	}
	g_lastObjectModel.store(-1, std::memory_order_relaxed);

	if (pObject)
	{
		pObject->ChangeToOriginalObjectMaterial();
	}

	return result;
}

// Manual SA-MP object rendering — covers the two cases the engine's own
// CRenderer::ScanWorld never reaches:
//   - out-of-bounds (m_bForceRender) objects: ScanWorld only scans the
//     in-bounds sector grid around the camera, OOB positions are never scanned
//   - in-bounds objects beyond the native scan/LOD range (~300m cap) but
//     within the server-specified m_fDrawDistance
// Mirrors the PC SA-MP pipeline (CObjectPool::Draw/DrawLast + CObject::Draw):
// server draw-distance culling, sphere-frustum culling through the engine's
// own CCamera::IsSphereVisible, opaque objects drawn immediately, transparent
// (drawLast = model flags bit1) objects collected and drawn far-to-near so
// alpha blending layers correctly.
namespace {

struct ManualObjectRenderEntry {
	CObject* obj;
	sa::CBaseModelInfo* modelInfo;
	float distSq;
	uint32_t sortKey;
};

// render is single-threaded on the game thread — static storage avoids
// per-frame stack allocations
ManualObjectRenderEntry s_opaqueObjects[MAX_OBJECTS];
int s_opaqueObjectCount = 0;
ManualObjectRenderEntry s_transparentObjects[MAX_OBJECTS];
int s_transparentObjectCount = 0;

// Reads RpMorphTarget[0].boundingSphere from an rpATOMIC using disassembly-verified
// arm32/arm64 RenderWare struct offsets (see rxOpenGLDefaultAtomicAllInOneNode below).
inline bool ReadAtomicGeometrySphere(const RwObject *rwObj, sa::CVector &outCenter, float &outRadius) noexcept
{
	const auto *rwBytes = reinterpret_cast<const uint8_t *>(rwObj);
	if (!rwBytes || rwBytes[0] != 1 /* rpATOMIC */)
	{
		return false;
	}
	constexpr size_t kAtomicGeomOff      = VER_x32 ? 24u : 48u;
	constexpr size_t kGeomNumMtOff       = VER_x32 ? 24u : 32u;
	constexpr size_t kGeomMorphTargetOff = VER_x32 ? 96u : 160u;
	constexpr size_t kMorphSphereOff     = VER_x32 ? 4u  : 8u;
	const auto *geom = *reinterpret_cast<const uint8_t *const *>(rwBytes + kAtomicGeomOff);
	if (!geom || *reinterpret_cast<const int32_t *>(geom + kGeomNumMtOff) < 1)
	{
		return false;
	}
	const auto *mt = *reinterpret_cast<const uint8_t *const *>(geom + kGeomMorphTargetOff);
	if (!mt)
	{
		return false;
	}
	const auto *sp = reinterpret_cast<const float *>(mt + kMorphSphereOff);
	const float r = sp[3];
	if (!std::isfinite(r) || r <= 0.0f)
	{
		return false;
	}
	outCenter.x = sp[0];
	outCenter.y = sp[1];
	outCenter.z = sp[2];
	outRadius = r;
	return true;
}

inline float ComputeTrueBoundSphere(const sa::CBaseModelInfo *modelInfo, const RwObject *rwObj,
	sa::CVector &outCenter) noexcept
{
	outCenter = sa::CVector{0.0f, 0.0f, 0.0f};
	float bestR = 0.0f;
	if (modelInfo && modelInfo->m_pColModel)
	{
		const sa::CSphere &sphere = modelInfo->m_pColModel->m_boundSphere;
		if (std::isfinite(sphere.m_fRadius) && sphere.m_fRadius > 0.0f)
		{
			bestR = sphere.m_fRadius;
			outCenter = sphere.m_vecCenter;
		}
	}
	sa::CVector geomCenter{};
	float geomR = 0.0f;
	if (ReadAtomicGeometrySphere(rwObj, geomCenter, geomR) && geomR > bestR)
	{
		bestR = geomR;
		outCenter = geomCenter;
	}
	return bestR;
}

inline sa::CVector TransformLocalCenter(const sa::CEntity *entity, const sa::CVector &localCenter) noexcept
{
	const sa::CVector &pos = entity->GetPosition();
	if (!entity->m_matrix)
	{
		return pos;
	}
	const sa::CVector &right = entity->GetRight();
	const sa::CVector &fwd = entity->GetForward();
	const sa::CVector &up = entity->GetUp();
	return sa::CVector{
		pos.x + right.x * localCenter.x + fwd.x * localCenter.y + up.x * localCenter.z,
		pos.y + right.y * localCenter.x + fwd.y * localCenter.y + up.y * localCenter.z,
		pos.z + right.z * localCenter.x + fwd.z * localCenter.y + up.z * localCenter.z
	};
}

} // namespace

// Track CMirrors::RenderReflections() so CRenderer_RenderEverythingBarRoads never
// redraws hundreds of OOB custom objects into the spherical vehicle env-map pass.
static bool s_bInReflectionPass = false;

DECL_HOOK(void, CRenderer_RenderEverythingBarRoads)
{
	// Ensure 3D world & 0.3.DL tiled surfaces always bind with GL_REPEAT rather than
	// any stale CLAMP left by 2D/UI/reflection passes (mobile _rwOpenGLSetRenderStateNoExtras
	// applies global TEXTUREADDRESS instead of RwTexture::filterAddressing).
	RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, reinterpret_cast<void *>(static_cast<uintptr_t>(rwTEXTUREADDRESSWRAP)));

	const uint64_t tInBounds0 = perfdiag::nowNs();
	CRenderer_RenderEverythingBarRoads();
	const uint64_t tInBounds1 = perfdiag::nowNs();
	perfdiag::g_counters.inBoundsRenderNs += (tInBounds1 - tInBounds0);

	if (!pNetGame)
	{
		return;
	}
	CObjectPool *pObjectPool = pNetGame->GetObjectPool();
	if (!pObjectPool)
	{
		return;
	}
	const int largestId = pObjectPool->GetLargestObjectId();
	if (largestId < 0)
	{
		return;
	}

	const uint8_t *pRefl = eng::as<uint8_t *>(eng::Sym::CMirrors_bRenderingReflection);
	const int32_t *pMirrorType = eng::as<int32_t *>(eng::Sym::CMirrors_TypeOfMirror);
	const bool bIsReflectionPass = s_bInReflectionPass
		|| (pRefl && *pRefl != 0)
		|| (pMirrorType && *pMirrorType == 3);
	if (bIsReflectionPass)
	{
		return;
	}

	RwMatrix matCam{};
	bool hasCam = false;
	if (pGame && pGame->GetCamera())
	{
		pGame->GetCamera()->GetMatrix(&matCam);
		hasCam = true;
	}
	if (!hasCam)
	{
		return;
	}

	float lodScale = 1.0f;
	if (auto *pLodScale = eng::as<float *>(eng::Sym::CRenderer_ms_lodDistScale))
	{
		if (std::isfinite(*pLodScale) && *pLodScale > 0.1f)
		{
			lodScale = *pLodScale;
		}
	}
	sa::CCamera* pEngineCam = &sa::getTheCamera();

	// Match HEAD / PC SA-MP: full CObject::PreRender + CRenderer::RenderOneNonRoad
	// within GTA:SA's native 300m range; direct RpAtomic/RpClump dispatch only beyond 300m.
	constexpr float kFullPreRenderDistSq = 300.0f * 300.0f;
	bool touchedCullMode = false;
	uintptr_t lastCullMode = 0;

	auto renderRwObjectDirect = [&touchedCullMode, &lastCullMode](CObject *obj, sa::CPhysical *entity, sa::CBaseModelInfo *modelInfo) {
		RwObject *rwObj = entity ? entity->m_pRwObject : nullptr;
		if (!rwObj)
		{
			return;
		}
		g_lastObjectModel.store(entity->m_nModelIndex, std::memory_order_relaxed);

		CObject *matObj = nullptr;
		if (obj->m_bHasCustomObjectMaterial)
		{
			obj->TryChangeToCustomObjectMaterial();
			matObj = obj;
		}

		// Match PC SA-MP CObject::Draw (object.cpp:1191-1194): model flags bit 6 (0x40) = cull backfaces.
		const uintptr_t cullMode = (modelInfo && (modelInfo->m_flags & 0x40u) != 0u)
			? static_cast<uintptr_t>(rwCULLMODECULLBACK)
			: static_cast<uintptr_t>(rwCULLMODECULLNONE);
		if (!touchedCullMode || cullMode != lastCullMode)
		{
			RwRenderStateSet(rwRENDERSTATECULLMODE, reinterpret_cast<void *>(cullMode));
			lastCullMode = cullMode;
			touchedCullMode = true;
		}

		{
		RainbowRenderProbe rainbow(entity);
		const uint8_t rwType = *reinterpret_cast<const uint8_t *>(rwObj);
		if (rwType == 1 /* rpATOMIC */)
		{
			constexpr size_t kAtomicRenderCbOff = VER_x32 ? 0x48u : 0x70u;
			using AtomicRenderFn = RpAtomic *(*)(RpAtomic *);
			auto *atomic = reinterpret_cast<RpAtomic *>(rwObj);
			auto fn = *reinterpret_cast<AtomicRenderFn const *>(reinterpret_cast<const uint8_t *>(atomic) + kAtomicRenderCbOff);
			if (fn)
			{
				fn(atomic);
			}
		}
		else if (rwType == 2 /* rpCLUMP */)
		{
			eng::fn::RpClumpRender(reinterpret_cast<RpClump *>(rwObj));
		}

		}
		g_lastObjectModel.store(-1, std::memory_order_relaxed);
		if (matObj)
		{
			matObj->ChangeToOriginalObjectMaterial();
		}
	};

	auto renderManualObject = [&](CObject *obj, sa::CBaseModelInfo *modelInfo, float distSq) {
		if (obj->NeedsPerFrameMatrixSync())
		{
			obj->UpdateRwMatrixAndFrame();
		}
		if (distSq < kFullPreRenderDistSq)
		{
			obj->Render();
		}
		else if (obj->m_entity && obj->m_entity->m_pRwObject)
		{
			renderRwObjectDirect(obj, obj->m_entity, modelInfo);
		}
	};

	s_opaqueObjectCount = 0;
	s_transparentObjectCount = 0;

	for (int i = 0; i <= largestId && i < MAX_OBJECTS; i++)
	{
		CObject *pObject = pObjectPool->GetAt(i);
		if (!pObject || pObject->IsTimedHidden())
		{
			continue;
		}
		sa::CPhysical *pEntity = pObject->m_entity;
		if (!pEntity || !pEntity->m_pRwObject || IsEntityPlaceable(pEntity))
		{
			continue;
		}

		const sa::CVector &pos = pEntity->GetPosition();
		const float origDx = pos.x - matCam.pos.x;
		const float origDy = pos.y - matCam.pos.y;
		const float origDz = pos.z - matCam.pos.z;
		const float origDistSq = origDx * origDx + origDy * origDy + origDz * origDz;

		const float drawDist = pObject->m_fDrawDistance;
		if (drawDist > 0.0f && origDistSq > drawDist * drawDist)
		{
			continue;
		}

		const int modelIndex = pObject->GetModelIndex();
		sa::CBaseModelInfo *pModelInfo = GetModelInfoByID(modelIndex);

		// Out-of-bounds SA-MP objects (m_bForceRender) are owned EXCLUSIVELY by this
		// pass (CRenderer_SetupEntityVisibility skips them so GTA:SA's ScanWorld never
		// double-renders them or fades large chunks to alpha=0 by origin distance).
		// In-bounds objects are owned by GTA:SA's native ScanWorld, except when server
		// drawDist exceeds the engine's native LOD distance (PC SA-MP long-range parity).
		if (!pObject->m_bForceRender)
		{
			float nativeDist = 300.0f;
			if (pModelInfo && pModelInfo->m_lodDistance > 0.0f)
			{
				const float scaled = pModelInfo->m_lodDistance * lodScale;
				if (scaled < nativeDist)
				{
					nativeDist = scaled;
				}
			}
			if (!(drawDist > nativeDist && origDistSq > nativeDist * nativeDist))
			{
				continue;
			}
		}

		const RwObject *rwObj = pEntity->m_pRwObject;
		const sa::CColModel *colModel = pModelInfo ? pModelInfo->m_pColModel : nullptr;
		const void *colKey = (colModel && colModel->m_pColData)
			? static_cast<const void *>(colModel->m_pColData)
			: static_cast<const void *>(colModel);
		sa::CVector localCenter{0.0f, 0.0f, 0.0f};
		float boundRadius = pObject->m_fCachedBoundRadius;
		if (pObject->m_pCachedBoundRwObj != rwObj || pObject->m_pCachedBoundColModel != colKey || boundRadius <= 0.0f)
		{
			boundRadius = ComputeTrueBoundSphere(pModelInfo, rwObj, localCenter);
			if (boundRadius <= 0.0f)
			{
				boundRadius = 50.0f;
			}
			pObject->m_pCachedBoundRwObj = rwObj;
			pObject->m_pCachedBoundColModel = colKey;
			pObject->m_fCachedBoundRadius = boundRadius;
			pObject->m_vecCachedBoundCenter = localCenter;
		}
		else
		{
			localCenter = pObject->m_vecCachedBoundCenter;
		}

		const sa::CVector worldCentre = TransformLocalCenter(pEntity, localCenter);
		if (!eng::fn::CCamera_IsSphereVisible(pEngineCam, &worldCentre, boundRadius))
		{
			continue;
		}

		const float dx = worldCentre.x - matCam.pos.x;
		const float dy = worldCentre.y - matCam.pos.y;
		const float dz = worldCentre.z - matCam.pos.z;
		const float distSq = dx * dx + dy * dy + dz * dz;

		// model flags bit1 (drawLast) marks alpha/transparent objects — they
		// must render after all opaque geometry far-to-near
		const bool bDrawLast = pModelInfo && ((pModelInfo->m_flags >> 1) & 1);
		if (bDrawLast && s_transparentObjectCount < MAX_OBJECTS)
		{
			s_transparentObjects[s_transparentObjectCount++] = {pObject, pModelInfo, distSq, 0u};
			continue;
		}

		if (s_opaqueObjectCount < MAX_OBJECTS)
		{
			const uint32_t txdKey = pModelInfo ? static_cast<uint32_t>(static_cast<uint16_t>(pModelInfo->m_txdIndex)) : 0u;
			const uint32_t sortKey = (txdKey << 16) | static_cast<uint32_t>(static_cast<uint16_t>(modelIndex));
			s_opaqueObjects[s_opaqueObjectCount++] = {pObject, pModelInfo, distSq, sortKey};
		}
		else
		{
			renderManualObject(pObject, pModelInfo, distSq);
		}
	}

	// Group opaque objects by (txdIndex, modelIndex) so shared VBOs and TXD textures stay hot
	// in RQVertexBuffer::Set and ES2BindActiveTextures caches.
	if (s_opaqueObjectCount > 1)
	{
		std::sort(s_opaqueObjects, s_opaqueObjects + s_opaqueObjectCount,
			[](const ManualObjectRenderEntry &a, const ManualObjectRenderEntry &b) {
				return a.sortKey < b.sortKey;
			});
	}
	for (int o = 0; o < s_opaqueObjectCount; ++o)
	{
		renderManualObject(s_opaqueObjects[o].obj, s_opaqueObjects[o].modelInfo, s_opaqueObjects[o].distSq);
	}

	if (s_transparentObjectCount > 1)
	{
		std::sort(s_transparentObjects, s_transparentObjects + s_transparentObjectCount,
			[](const ManualObjectRenderEntry &a, const ManualObjectRenderEntry &b) {
				return a.distSq > b.distSq;
			});
	}
	for (int t = 0; t < s_transparentObjectCount; ++t)
	{
		renderManualObject(s_transparentObjects[t].obj, s_transparentObjects[t].modelInfo, s_transparentObjects[t].distSq);
	}

	if (touchedCullMode)
	{
		RwRenderStateSet(rwRENDERSTATECULLMODE, reinterpret_cast<void *>(static_cast<uintptr_t>(rwCULLMODECULLBACK)));
	}

	perfdiag::g_counters.oobOpaqueDraws += static_cast<uint64_t>(s_opaqueObjectCount);
	perfdiag::g_counters.oobTransDraws += static_cast<uint64_t>(s_transparentObjectCount);
	perfdiag::g_counters.oobRenderNs += (perfdiag::nowNs() - tInBounds1);
}

DECL_HOOK(void, CWorld_ProcessPedsAfterPreRender)
{
	CWorld_ProcessPedsAfterPreRender();

	if (pNetGame)
	{
		CPlayerPool *pPlayerPool = pNetGame->GetPlayerPool();
		if (pPlayerPool)
		{
			pPlayerPool->ProcessAttachedObjects();
		}
	}
}

static void SaveAndForceUVWrap(void*& savedAddr)
{
	savedAddr = (void*) (uintptr_t) rwTEXTUREADDRESSWRAP;
	eng::fn::RwRenderStateGet<RwBool>( rwRENDERSTATETEXTUREADDRESS, &savedAddr);
	if (savedAddr != (void*) (uintptr_t) rwTEXTUREADDRESSWRAP) {
		RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*) (uintptr_t) rwTEXTUREADDRESSWRAP);
	}
}

static void RestoreUVWrap(void* savedAddr)
{
	if (savedAddr != (void*) (uintptr_t) rwTEXTUREADDRESSWRAP) {
		RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, savedAddr);
	}
}

DECL_HOOK(RpMaterial*, MaterialUpdateUVAnimCB, RpMaterial* material, void* data)
{
	return DriveUVAnimMaterialCB(material, data);
}

DECL_HOOK(void, rpMatFXOpenGLAllInOneRenderCB, RwResEntry *resEntry, uintptr_t object, uint8_t type, uint32_t flags)
{
	if (!resEntry || !object)
	{
		return;
	}
	++perfdiag::g_counters.atomicCallbacks;

	bool bHasDualUV = false;
	RwMatrix* uvMat = (type == 1 /*rpATOMIC*/)
			? FindAtomicUVAnimMatrix(reinterpret_cast<RpAtomic*>(object), &bHasDualUV)
			: nullptr;
	void* savedAddr = nullptr;
	if (uvMat) {
		// _rwOpenGLSetRenderStateNoExtras applies the global TEXTUREADDRESS state
		// rather than RwTexture::filterAddressing; force WRAP so scrolling UVs tile.
		SaveAndForceUVWrap(savedAddr);
		// Stock _rpMatFXOpenGLAllInOneRenderCB only switches on effects 1..5 and
		// drops effect 6 (rpMATFXEFFECTDUALUVTRANSFORM) to default render.
		if (bHasDualUV) {
			eng::fn::emu_SetTextureMatrixEnabled( (float*) uvMat, (uint8_t) 1);
		}
	}
	rpMatFXOpenGLAllInOneRenderCB(resEntry, object, type, flags);
	if (uvMat) {
		if (bHasDualUV) {
			eng::fn::emu_SetTextureMatrixEnabled( (float*) nullptr, (uint8_t) 0);
		}
		RestoreUVWrap(savedAddr);
	}
}

DECL_HOOK(int, CustomPipeRenderCB, RwResEntry *resEntry, uintptr_t object, uint8_t type, uint32_t flags)
{
	if (!resEntry || !object)
	{
		spdlog::warn("CustomPipeRenderCB: Prevent crash - resEntry or object is null");
		return 0;
	}
	++perfdiag::g_counters.atomicCallbacks;

	RwMatrix* uvMat = (type == 1 /*rpATOMIC*/) ? FindAtomicUVAnimMatrix(reinterpret_cast<RpAtomic*>(object)) : nullptr;
	void* savedAddr = nullptr;
	if (uvMat) {
		SaveAndForceUVWrap(savedAddr);
		eng::fn::emu_SetTextureMatrixEnabled( (float*) uvMat, (uint8_t) 1);
	}
	int ret = CustomPipeRenderCB(resEntry, object, type, flags);
	if (uvMat) {
		eng::fn::emu_SetTextureMatrixEnabled( (float*) nullptr, (uint8_t) 0);
		RestoreUVWrap(savedAddr);
	}
	return ret;
}

DECL_HOOK(int, CustomBuildingPipeRenderCB, RwResEntry *resEntry, uintptr_t object, uint8_t type, uint32_t flags)
{
	if (!resEntry || !object)
	{
		return 0;
	}
	++perfdiag::g_counters.atomicCallbacks;

	RwMatrix* uvMat = (type == 1 /*rpATOMIC*/) ? FindAtomicUVAnimMatrix(reinterpret_cast<RpAtomic*>(object)) : nullptr;
	void* savedAddr = nullptr;
	if (uvMat) {
		SaveAndForceUVWrap(savedAddr);
		eng::fn::emu_SetTextureMatrixEnabled( (float*) uvMat, (uint8_t) 1);
	}
	int ret = CustomBuildingPipeRenderCB(resEntry, object, type, flags);
	if (uvMat) {
		eng::fn::emu_SetTextureMatrixEnabled( (float*) nullptr, (uint8_t) 0);
		RestoreUVWrap(savedAddr);
	}
	return ret;
}

DECL_HOOK(int, rxOpenGLDefaultAllInOneRenderCB, RwResEntry *resEntry, uintptr_t object, uint8_t type, uint32_t flags)
{
	if (!resEntry || !object)
	{
		spdlog::warn("rxOpenGLDefaultAllInOneRenderCB: Prevent crash - resEntry or object is null");
		return 0;
	}
	++perfdiag::g_counters.atomicCallbacks;

	RwMatrix* uvMat = (type == 1 /*rpATOMIC*/) ? FindAtomicUVAnimMatrix(reinterpret_cast<RpAtomic*>(object)) : nullptr;
	void* savedAddr = nullptr;
	if (uvMat) {
		SaveAndForceUVWrap(savedAddr);
		eng::fn::emu_SetTextureMatrixEnabled( (float*) uvMat, (uint8_t) 1);
	}
	int ret = rxOpenGLDefaultAllInOneRenderCB(resEntry, object, type, flags);
	if (uvMat) {
		eng::fn::emu_SetTextureMatrixEnabled( (float*) nullptr, (uint8_t) 0);
		RestoreUVWrap(savedAddr);
	}
	return ret;
}

DECL_HOOK(RwBool, _RwTextureDestroy, uintptr_t texture)
{
	if (!texture)
	{
		spdlog::warn("RwTextureDestroy: Prevent crash");
		return 0;
	}
	return _RwTextureDestroy(texture);
}

DECL_HOOK(void *, RwFrameAddChild, void *parent, void *child)
{
	if (!parent || !child)
	{
		spdlog::warn("RwFrameAddChild: Prevent crash");
		return nullptr;
	}
	return RwFrameAddChild(parent, child);
}

DECL_HOOK(uint8_t *, RLEDecompress, uint8_t *dest, unsigned int destSize, const uint8_t *src, unsigned int segSize, unsigned int escape)
{
	if (!dest || !src)
	{
		spdlog::warn("RLEDecompress: Prevent crash");
		return nullptr;
	}
	return RLEDecompress(dest, destSize, src, segSize, escape);
}

DECL_HOOK(int, RwResourcesFreeResEntry, RwResEntry *a1)
{
	if (!a1)
	{
		spdlog::warn("RwResourcesFreeResEntry: Prevent crash");
		return 0;
	}
	return RwResourcesFreeResEntry(a1);
}

static void SanitizeAlphaLinkList(void *listPtr, const char *name)
{
	if (!listPtr) return;
	// CLinkList<AlphaObjectInfo>: 4 sentinel CLinks (usedHead, usedTail, freeHead, freeTail).
	// On arm64: sizeof(CLink)=40 (item 24B, prev +24, next +32).
	// On arm32: sizeof(CLink)=20 (item 12B, prev +12, next +16).
	constexpr size_t kLinkSize = VER_x32 ? 20 : 40;
	constexpr size_t kPrevOff  = VER_x32 ? 12 : 24;
	constexpr size_t kNextOff  = VER_x32 ? 16 : 32;

	uint8_t *head = reinterpret_cast<uint8_t *>(listPtr);
	uint8_t *tail = head + kLinkSize;

	auto getNext = [](uint8_t *node) -> uint8_t * {
		return *reinterpret_cast<uint8_t **>(node + kNextOff);
	};
	auto getPrev = [](uint8_t *node) -> uint8_t * {
		return *reinterpret_cast<uint8_t **>(node + kPrevOff);
	};
	auto setNext = [](uint8_t *node, uint8_t *v) {
		*reinterpret_cast<uint8_t **>(node + kNextOff) = v;
	};
	auto setPrev = [](uint8_t *node, uint8_t *v) {
		*reinterpret_cast<uint8_t **>(node + kPrevOff) = v;
	};

	uint8_t *cur = getNext(head);
	bool corrupted = (cur == nullptr);
	int steps = 0;
	while (!corrupted && cur != tail)
	{
		if (++steps > 4096)
		{
			corrupted = true;
			break;
		}
		uint8_t *p = getPrev(cur);
		uint8_t *n = getNext(cur);
		if (!p || !n)
		{
			corrupted = true;
			break;
		}
		cur = n;
	}

	if (corrupted)
	{
		static int s_logBudget = 20;
		if (s_logBudget > 0)
		{
			--s_logBudget;
			spdlog::warn("CVisibilityPlugins::InitAlphaEntityList: repaired corrupted {}", name);
		}
		setNext(head, tail);
		setPrev(tail, head);
	}
}

void SanitizeAllAlphaLinkLists()
{
	static void *s_alphaList = eng::as<void *>(eng::Sym::CVisibilityPlugins_m_alphaList);
	static void *s_boatList = eng::as<void *>(eng::Sym::CVisibilityPlugins_m_alphaBoatAtomicList);
	static void *s_entityList = eng::as<void *>(eng::Sym::CVisibilityPlugins_m_alphaEntityList);
	static void *s_underwaterList = eng::as<void *>(eng::Sym::CVisibilityPlugins_m_alphaUnderwaterEntityList);
	static void *s_lastList = eng::as<void *>(eng::Sym::CVisibilityPlugins_m_alphaReallyDrawLastList);

	SanitizeAlphaLinkList(s_alphaList, "m_alphaList");
	SanitizeAlphaLinkList(s_boatList, "m_alphaBoatAtomicList");
	SanitizeAlphaLinkList(s_entityList, "m_alphaEntityList");
	SanitizeAlphaLinkList(s_underwaterList, "m_alphaUnderwaterEntityList");
	SanitizeAlphaLinkList(s_lastList, "m_alphaReallyDrawLastList");
}

DECL_HOOK(int, rxOpenGLDefaultAtomicAllInOneNode, void *self, const void *params)
{
	if (params)
	{
		const auto *atomic = *reinterpret_cast<const uint8_t *const *>(params);
		if (atomic)
		{
			// Disassembly-verified RenderWare offsets in libGTASA.so 2.10:
			//   arm32: _rxOpenGLDefaultAtomicAllInOneNode @ 0x220eb0, InstanceVertexArray @ 0x221060
			//   arm64: _rxOpenGLDefaultAtomicAllInOneNode @ 0x2cb5e0, InstanceVertexArray @ 0x2cb820
			// rpworld.h's RpGeometry/RpAtomic struct layouts drift by 8 bytes on arm64, so use raw offsets.
			constexpr size_t kAtomicRepEntryOff  = VER_x32 ? 20  : 40;
			constexpr size_t kAtomicGeomOff      = VER_x32 ? 24  : 48;
			constexpr size_t kAtomicStartMtOff   = VER_x32 ? 80  : 124;
			constexpr size_t kAtomicEndMtOff     = VER_x32 ? 82  : 126;
			constexpr size_t kGeomFlagsOff       = VER_x32 ? 8   : 16;
			constexpr size_t kGeomNumVertsOff    = VER_x32 ? 20  : 28;
			constexpr size_t kGeomNumMtOff       = VER_x32 ? 24  : 32;
			constexpr size_t kGeomMeshOff        = VER_x32 ? 88  : 144;
			constexpr size_t kGeomRepEntryOff    = VER_x32 ? 92  : 152;
			constexpr size_t kGeomMorphTargetOff = VER_x32 ? 96  : 160;
			constexpr size_t kMeshNumMeshesOff   = 4;
			constexpr size_t kMeshSerialOff      = 6;
			constexpr size_t kResEntrySerialOff  = VER_x32 ? 24  : 48;
			constexpr size_t kMorphTargetSize    = VER_x32 ? 28  : 40;
			constexpr size_t kMorphVertsOff      = VER_x32 ? 20  : 24;
			constexpr uint32_t kRpGeometryNative = 0x01000000u;

			const auto *geom = *reinterpret_cast<const uint8_t *const *>(atomic + kAtomicGeomOff);
			if (geom)
			{
				const uint32_t geomFlags = *reinterpret_cast<const uint32_t *>(geom + kGeomFlagsOff);
				const int32_t numVertices = *reinterpret_cast<const int32_t *>(geom + kGeomNumVertsOff);
				const auto *mesh = *reinterpret_cast<const uint8_t *const *>(geom + kGeomMeshOff);
				// Mobile GTA:SA DFFs use rpGEOMETRYNATIVE (verts stored in native GL stream, morphTarget.verts is intentionally null)
				if ((geomFlags & kRpGeometryNative) == 0 &&
					numVertices >= 1 && mesh && *reinterpret_cast<const uint16_t *>(mesh + kMeshNumMeshesOff) != 0)
				{
					const int32_t numMorphTargets = *reinterpret_cast<const int32_t *>(geom + kGeomNumMtOff);
					const auto *repEntry = (numMorphTargets == 1)
						? *reinterpret_cast<const uint8_t *const *>(geom + kGeomRepEntryOff)
						: *reinterpret_cast<const uint8_t *const *>(atomic + kAtomicRepEntryOff);

					bool needsInstance = (repEntry == nullptr);
					if (!needsInstance)
					{
						const uint16_t entrySerial = *reinterpret_cast<const uint16_t *>(repEntry + kResEntrySerialOff);
						const uint16_t meshSerial = *reinterpret_cast<const uint16_t *>(mesh + kMeshSerialOff);
						if (entrySerial != meshSerial)
						{
							needsInstance = true;
						}
					}

					if (needsInstance)
					{
						const int16_t startMt = *reinterpret_cast<const int16_t *>(atomic + kAtomicStartMtOff);
						const int16_t endMt = *reinterpret_cast<const int16_t *>(atomic + kAtomicEndMtOff);
						const auto *morphTargets = *reinterpret_cast<const uint8_t *const *>(geom + kGeomMorphTargetOff);

						auto hasValidVerts = [&](int16_t mt) -> bool {
							if (!morphTargets || mt < 0 || mt >= numMorphTargets) return false;
							const void *verts = *reinterpret_cast<const void *const *>(
								morphTargets + static_cast<size_t>(mt) * kMorphTargetSize + kMorphVertsOff);
							return verts != nullptr;
						};

						if (!hasValidVerts(startMt) || (endMt != startMt && !hasValidVerts(endMt)))
						{
							static int s_skipLogBudget = 20;
							if (s_skipLogBudget > 0)
							{
								--s_skipLogBudget;
								spdlog::warn("rxOpenGLDefaultAtomicAllInOneNode: skip atomic with null verts & no repEntry (model={}, numMt={}, startMt={}, endMt={})",
									g_lastObjectModel.load(std::memory_order_relaxed), numMorphTargets, startMt, endMt);
							}
							return 1;
						}
					}
				}
			}
		}
	}
	return rxOpenGLDefaultAtomicAllInOneNode(self, params);
}

DECL_HOOK(int, TextureDatabaseRuntime_GetEntry, uintptr_t _this, const char *a2, bool *a3)
{
	if (!_this)
	{
		spdlog::warn("TextureDatabaseRuntime_GetEntry: Prevent crash");
		return -1;
	}
	return TextureDatabaseRuntime_GetEntry(_this, a2, a3);
}

float *m_f3rdPersonCHairMultX, *m_f3rdPersonCHairMultY;

DECL_HOOK(void, DrawCrosshair)
{
	if (Settings::crosshairStyle() != 0)
	{
		// Custom crosshair (1..3) drawn via ImGui in UI::drawList(), or Hidden (4)
		return;
	}
	if (!m_f3rdPersonCHairMultX || !m_f3rdPersonCHairMultY)
	{
		DrawCrosshair();
		return;
	}
	float save1 = *m_f3rdPersonCHairMultX;
	*m_f3rdPersonCHairMultX = 0.52f;

	float save2 = *m_f3rdPersonCHairMultY;
	*m_f3rdPersonCHairMultY = 0.435f;

	DrawCrosshair();

	*m_f3rdPersonCHairMultX = save1;
	*m_f3rdPersonCHairMultY = save2;
}

DECL_HOOK(float, CDraw_CalculateAspectRatio)
{
	float ar = CDraw_CalculateAspectRatio();
	int mode = Settings::aspectRatio();
	if (mode > 0)
	{
		switch (mode)
		{
		case 1: ar = 16.0f / 9.0f; break;
		case 2: ar = 20.0f / 9.0f; break;
		case 3: ar = 21.0f / 9.0f; break;
		case 4: ar = 16.0f / 10.0f; break;
		case 5: ar = 4.0f / 3.0f; break;
		default: break;
		}
		if (auto* pAr = eng::as<float*>(eng::Sym::CDraw_ms_fAspectRatio))
		{
			*pAr = ar;
		}
	}
	return ar;
}

void Hooks::installCrosshairFixHooks()
{
	spdlog::info("Installing crosshair fix hooks...");

	m_f3rdPersonCHairMultX = eng::as<float *>(eng::Sym::CCamera_m_f3rdPersonCHairMultX);
	m_f3rdPersonCHairMultY = eng::as<float *>(eng::Sym::CCamera_m_f3rdPersonCHairMultY);

	REG_HOOK(Boot, CHud_DrawCrossHairs, DrawCrosshair, "Custom crosshair position & visibility");
}

DECL_HOOK(void*, RenderQueue_Ctor, void* self)
{
	void* ret = RenderQueue_Ctor(self);
	if (self)
	{
		// Mobile libGTASA.so allocates only 1MB (512KB on low-spec) for RenderQueue's inline
		// command ring buffer. High-poly 0.3.DL models upload >1MB vertex buffers inline via
		// RQVertexBuffer::Update() -> Flush() -> unconditional memcpy, overflowing into the
		// trailing Scudo guard page (SEGV_ACCERR). Expand to 8MB here before
		// RenderQueue::Initialize() spawns GraphicsThread (single-threaded, zero race).
		constexpr size_t kStartOff  = VER_x32 ? 0x260u : 0x3F8u;
		constexpr size_t kEndOff    = VER_x32 ? 0x264u : 0x400u;
		constexpr size_t kReadOff   = VER_x32 ? 0x268u : 0x408u;
		constexpr size_t kCommitOff = VER_x32 ? 0x270u : 0x418u;
		constexpr size_t kCursorOff = VER_x32 ? 0x274u : 0x420u;
		constexpr size_t kTargetBytes   = 8u * 1024u * 1024u;
		constexpr size_t kFallbackBytes = 4u * 1024u * 1024u;

		auto* base = static_cast<uint8_t*>(self);
		auto& bufStart  = *reinterpret_cast<uint8_t**>(base + kStartOff);
		auto& bufEnd    = *reinterpret_cast<uint8_t**>(base + kEndOff);
		auto& readPtr   = *reinterpret_cast<uint8_t**>(base + kReadOff);
		auto& commitPtr = *reinterpret_cast<uint8_t**>(base + kCommitOff);
		auto& cursorPtr = *reinterpret_cast<uint8_t**>(base + kCursorOff);

		if (bufStart && bufEnd > bufStart)
		{
			const size_t oldCap = static_cast<size_t>(bufEnd - bufStart);
			if (oldCap < kTargetBytes)
			{
				size_t newCap = kTargetBytes;
				auto* newBuf = static_cast<uint8_t*>(std::malloc(newCap));
				if (!newBuf)
				{
					newCap = kFallbackBytes;
					newBuf = static_cast<uint8_t*>(std::malloc(newCap));
				}
				if (newBuf)
				{
					std::free(bufStart);
					bufStart  = newBuf;
					bufEnd    = newBuf + newCap;
					readPtr   = newBuf;
					commitPtr = newBuf;
					cursorPtr = newBuf;
					spdlog::info("RenderQueue buffer expanded: {} KB -> {} KB", oldCap / 1024u, newCap / 1024u);
				}
			}
		}
	}
	return ret;
}

DECL_HOOK(int32_t, CRenderer_SetupEntityVisibility, sa::CEntity *entity, float &outDist)
{
	if (entity && entity->m_nType == sa::ENTITY_TYPE_OBJECT)
	{
		const sa::CVector &pos = entity->GetPosition();
		if (std::fabs(pos.x) > 3000.0f || std::fabs(pos.y) > 3000.0f)
		{
			// Out-of-bounds world SA-MP CObjects (m_bForceRender, NOT ped-attached objects
			// which live outside CObjectPool and rely on ScanWorld!) are rendered exclusively
			// by CRenderer_RenderEverythingBarRoads. Returning 0 here eliminates both 200%
			// double-rendering and GTA:SA's origin-distance alpha=0 fade-out on large OOB chunks.
			if (CObject *pObj = CObject::FindByGtaEntity(entity); pObj && pObj->m_bForceRender && !pObj->m_bAttachedToPed)
			{
				return 0;
			}
		}
	}

	return CRenderer_SetupEntityVisibility(entity, outDist);
}

DECL_HOOK(void, CMirrors_RenderReflections)
{
	const int32_t *pMirrorType = eng::as<int32_t *>(eng::Sym::CMirrors_TypeOfMirror);
	const bool bHasInteriorMirror = (pMirrorType && *pMirrorType != 0 && *pMirrorType != 3);
	if (!bHasInteriorMirror && pNetGame)
	{
		if (CVehiclePool *pVehPool = pNetGame->GetVehiclePool(); pVehPool && pVehPool->m_iLastVehicleID < 0)
		{
			// Zero streamed vehicles and no interior mirror: spherical vehicle chrome env-map is unused.
			return;
		}
	}

	s_bInReflectionPass = true;
	CMirrors_RenderReflections();
	s_bInReflectionPass = false;
}

void InstallRenderHooks()
{
	REG_HOOK(Boot, RenderQueue_Ctor, RenderQueue_Ctor, "Expand RenderQueue ring buffer for >1MB 0.3.DL VBOs");
	REG_HOOK(Boot, CRenderer_SetupEntityVisibility, CRenderer_SetupEntityVisibility, "Give OOB SA-MP CObjects single-owner rendering");
	REG_HOOK(Boot, CMirrors_RenderReflections, CMirrors_RenderReflections, "Skip unused vehicle env-map & guard OOB reflection redraw");
	REG_HOOK(Boot, CDraw_CalculateAspectRatio, CDraw_CalculateAspectRatio, "Custom aspect ratio override");
	REG_HOOK(Boot, CObject_Render, CObject_Render, "Object custom material/text & UVAnim");
	REG_HOOK(Boot, CRenderer_RenderEverythingBarRoads, CRenderer_RenderEverythingBarRoads, "Force-render OOB objects");
	REG_HOOK(Boot, CWorld_ProcessPedsAfterPreRender, CWorld_ProcessPedsAfterPreRender, "Render player attached objects");

	REG_HOOK(Boot, CRadar_ClearBlip, CRadar_ClearBlip, "Guard invalid radar blip clear");
	REG_HOOK(Boot, CWorld_FindPlayerSlotWithPedPointer, CWorld_FindPlayerSlotWithPedPointer, "Resolve remote player slot");
	REG_HOOK(Boot, MaterialUpdateUVAnimCB, MaterialUpdateUVAnimCB, "World/object UVAnim material update");
	REG_HOOK(Boot, rpMatFXOpenGLAllInOneRenderCB, rpMatFXOpenGLAllInOneRenderCB, "Null-safe MatFX render");
	REG_HOOK(Boot, CCustomBuildingDNPipeline_CustomPipeRenderCB, CustomPipeRenderCB, "Custom building DN pipeline render");
	REG_HOOK(Boot, CCustomBuildingPipeline_CustomPipeRenderCB, CustomBuildingPipeRenderCB, "Custom building pipeline render");
	REG_HOOK(Boot, rxOpenGLDefaultAllInOneRenderCB, rxOpenGLDefaultAllInOneRenderCB, "OpenGL default render wrap/guard");
	REG_HOOK(Boot, RwTextureDestroy, _RwTextureDestroy, "Guard RwTexture double-destroy");
	REG_HOOK(Boot, RwFrameAddChild, RwFrameAddChild, "Guard RwFrameAddChild null/cycle");
	REG_HOOK(Boot, RLEDecompress, RLEDecompress, "Bounds-safe RLEDecompress");
	REG_HOOK(Boot, RwResourcesFreeResEntry, RwResourcesFreeResEntry, "Guard RwResourcesFreeResEntry");
	REG_HOOK(Boot, rxOpenGLDefaultAtomicAllInOneNode, rxOpenGLDefaultAtomicAllInOneNode, "Guard OpenGL atomic node render");
	REG_HOOK(Boot, TextureDatabaseRuntime_GetEntry, TextureDatabaseRuntime_GetEntry, "Texture DB entry lookup guard");
	REG_HOOK(Boot, CPlayerPed_GetPlayerInfoForThisPlayerPed, GetPlayerInfoForThisPlayerPed, "Map ped to relocated WORLD_PLAYERS");

	if (!eglGetProcAddress("glAlphaFuncQCOM"))
	{
		if (eglGetProcAddress("glAlphaFunc"))
		{
			*((void **)(g_saSym->Abs(addr::glAlphaFuncQCOM_slot))) = (void *)eglGetProcAddress("glAlphaFunc");
			patches::registerData("glAlphaFuncQCOM.fallback", "Bind glAlphaFunc into glAlphaFuncQCOM slot",
				patches::Scope::Boot, g_saSym->Abs<uintptr_t>(addr::glAlphaFuncQCOM_slot));
		}
		else
		{
			REG_HOOK(Boot, RQ_Command_rqSetAlphaTest, RQCommand_rqSetAlphaTest, "Fallback alpha test hook when glAlphaFunc absent");
		}
	}
}
