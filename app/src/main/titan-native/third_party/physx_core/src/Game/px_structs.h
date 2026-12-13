#ifndef PX_STRUCTS_H
#define PX_STRUCTS_H
// === Auto-split from PhysX.h (2026-07-18). Behavior-identical slice.
// === Include ONLY via PhysX.h (ordered umbrella); depends on prior modules.
// === namespace PhysX: PhysX/UE4 engine struct mirrors (shape/body/geometry/heightfield).

namespace PhysX
{
    enum class PxConcreteType : uint16_t
    {

        eUNDEFINED,

        eHEIGHTFIELD,
        eCONVEX_MESH,
        eTRIANGLE_MESH_BVH33,
        eTRIANGLE_MESH_BVH34,
        eCLOTH_FABRIC,

        eRIGID_DYNAMIC,
        eRIGID_STATIC,
        eSHAPE,
        eMATERIAL,
        eCONSTRAINT,
        eCLOTH,
        ePARTICLE_SYSTEM,
        ePARTICLE_FLUID,
        eAGGREGATE,
        eARTICULATION,
        eARTICULATION_LINK,
        eARTICULATION_JOINT,
        ePRUNING_STRUCTURE,

        ePHYSX_CORE_COUNT,
        eFIRST_PHYSX_EXTENSION = 256,
        eFIRST_VEHICLE_EXTENSION = 512,
        eFIRST_USER_EXTENSION = 1024
    };

    enum class PxBaseFlag : uint16_t
    {
        eOWNS_MEMORY = (1 << 0),
        eIS_RELEASABLE = (1 << 1)
    };

    enum class PxRigidBodyFlag : uint8_t
    {

        eKINEMATIC = (1 << 0), //!< Enable kinematic mode for the body.

        eUSE_KINEMATIC_TARGET_FOR_SCENE_QUERIES = (1 << 1),

        eENABLE_CCD = (1 << 2), //!< Enable CCD for the body.

        eENABLE_CCD_FRICTION = (1 << 3),

        eENABLE_POSE_INTEGRATION_PREVIEW = (1 << 4),

        eENABLE_SPECULATIVE_CCD = (1 << 5),

        eENABLE_CCD_MAX_CONTACT_IMPULSE = (1 << 6)
    };

    struct PxMatrix3x3T
    {

        physx::PxVec3 column0{};
        physx::PxVec3 column1{};
        physx::PxVec3 column2{};

        PxMatrix3x3T() = default;

        PxMatrix3x3T(const physx::PxVec4& q)
        {
            const float x = q.x;
            const float y = q.y;
            const float z = q.z;
            const float w = q.w;

            const float x2 = x + x;
            const float y2 = y + y;
            const float z2 = z + z;

            const float xx = x2 * x;
            const float yy = y2 * y;
            const float zz = z2 * z;

            const float xy = x2 * y;
            const float xz = x2 * z;
            const float xw = x2 * w;

            const float yz = y2 * z;
            const float yw = y2 * w;
            const float zw = z2 * w;

            column0 = physx::PxVec3(1.0f - yy - zz, xy + zw, xz - yw);
            column1 = physx::PxVec3(xy - zw, 1.0f - xx - zz, yz + xw);
            column2 = physx::PxVec3(xz + yw, yz - xw, 1.0f - xx - yy);
        }

        PxMatrix3x3T(const physx::PxVec3& col0, const physx::PxVec3& col1, const physx::PxVec3& col2)
                : column0(col0), column1(col1), column2(col2)
        {
        }

        const PxMatrix3x3T getTranspose() const
        {
            const physx::PxVec3 v0(column0.x, column1.x, column2.x);
            const physx::PxVec3 v1(column0.y, column1.y, column2.y);
            const physx::PxVec3 v2(column0.z, column1.z, column2.z);

            return PxMatrix3x3T(v0, v1, v2);
        }

        const physx::PxVec3 transform(const physx::PxVec3& other) const
        {
            return column0 * other.x + column1 * other.y + column2 * other.z;
        }

        const PxMatrix3x3T operator*(const PxMatrix3x3T& other) const
        {
            // Rows from this <dot> columns from other
            // column0 = transform(other.column0) etc
            return PxMatrix3x3T(transform(other.column0), transform(other.column1), transform(other.column2));
        }

        inline const physx::PxVec3 operator*(const physx::PxVec3& vec) const
        {
            return transform(vec);
        }
    };

    //struct PxsRigidCore
    struct PxsRigidCoreT
    {
        alignas(16)
        physx::PxTransform mBodyToWorld alignas(16);
        PxRigidBodyFlag Flags{};// API body flags
        uint8_t m_idt_body_to_actor{};// PT: true if PxsBodyCore::body2Actor is identity
        uint16_t m_solver_iteration_counts{};//vel iters are in low word and pos iters in high word.
    };

    struct BodyCoreT
    {
        char mPad[0x10]{};
        alignas(16) PxsRigidCoreT mCore {};
        alignas(16) physx::PxTransform mBodyToActor;
    };

    // rigid base class
    struct BodyT
    {
        char mPad[0x60]{};
        uint64_t mScene{};
        uint64_t mControlState{};
        uint64_t mStreamPtr{};
        BodyCoreT mRigid{};
    };


    struct PxActorT
    {
        //= ATTENTION! =====================================================================================
        // Changing the data layout of this class breaks the binary serialization format.  See comments for
        // PX_BINARY_SERIAL_VERSION.  If a modification is required, please adjust the getBinaryMetaData
        // function.  If the modification is made on a custom branch, please change PX_BINARY_SERIAL_VERSION
        // accordingly.
        //==================================================================================================
        char mPad[0x8]{};
        PxConcreteType mType{};// concrete type identifier - see PxConcreteType.
        PxBaseFlag mBaseFlags{};// internal flags
    };

    struct PxGeometryT
    {
        PxGeometryType mType{};
    };

    struct PxBoxGeometry : PxGeometryT
    {

        // 盒子宽度、高度和深度的一半。
        physx::PxVec3 mHalfExtents{};

        bool valid()
        {

            if (mType != PxGeometryType::eBOX) return false;
            // if (!halfExtents.isFinite())
            //	return false;
            if (mHalfExtents.x <= 0.0f || mHalfExtents.y <= 0.0f || mHalfExtents.z <= 0.0f) return false;

            return true;
        }
    };

    struct PxSphereGeometryT : PxGeometryT
    {
        float mRadius{};

        bool valid()
        {

            if (mType != PxGeometryType::eSPHERE) return false;
            // if (!halfExtents.isFinite())
            //	return false;
            if (mRadius <= 0.f) return false;
            return true;
        }
    };

    struct PxCapsuleGeometryT : PxGeometryT
    {

        float mRadius{};
        float mHalfHeight{};

        bool valid()
        {

            if (mType != PxGeometryType::eCAPSULE)
                return false;
            // if (!halfExtents.isFinite())
            //	return false;
            if (mRadius <= 0.f || mHalfHeight <= 0.f)
                return false;

            return true;
        }
    };

    struct PxMeshScale
    {
    public:
        physx::PxVec3 transform(const physx::PxVec3& v) const
        {
            return rotation.rotateInv(scale.multiply(rotation.rotate(v)));
        }

        physx::PxVec3 scale;	  //!< A nonuniform scaling
        physx::PxQuat rotation; //!< The orientation of the scaling axes
    };

    struct CenterExtentsT
    {

        physx::PxVec3 mCenter{};
        physx::PxVec3 mExtents{};
    };

    struct PxPlaneT
    {
        physx::PxVec3 n; //!< The normal to the plane
        float d;  //!< The distance from the origin
        bool operator==(const PxPlaneT& p) const
        {
            return n == p.n && d == p.d;
        }
    };

    struct HullPolygonDataT
    {

        PxPlaneT mPlane; //!< Plane equation for this polygon	//Could drop 4th elem as it can be computed from any vertex as: d = - p.dot(n);
        uint16_t mVRef8;   //!< Offset of vertex references in hull vertex data (CS: can we assume indices are tightly packed and offsets are ascending?? DrawObjects makes and uses this assumption)
        uint8_t mNbVerts;  //!< Number of vertices/edges in the polygon
        uint8_t mMinIndex; //!< Index of the polygon vertex that has minimal projection along this plane's normal.
    };

    template <typename storageType, storageType bitMask>
    class PxBitAndDataT
    {
    public:
        PxBitAndDataT(const physx::PxEMPTY)
        {
        }
        PxBitAndDataT() : mData(0)
        {
        }
        PxBitAndDataT(storageType data, bool bit = false)
        {
            mData = bit ? storageType(data | bitMask) : data;
        }

        operator storageType() const
        {
            return storageType(mData & ~bitMask);
        }
        void setBit()
        {
            mData |= bitMask;
        }
        void clearBit()
        {
            mData &= ~bitMask;
        }
        storageType isBitSet() const
        {
            return storageType(mData & bitMask);
        }

    protected:
        storageType mData;
    };
    typedef PxBitAndDataT<unsigned char, 0x80> PxBitAndByte;
    typedef PxBitAndDataT<unsigned short, 0x8000> PxBitAndWord;
    typedef PxBitAndDataT<unsigned int, 0x80000000> PxBitAndDword;
    template<uint8_t TNumBytes>
    struct PxPadding
    {
        uint8_t mPadding[TNumBytes];
        PxPadding()
        {
            for ( uint8_t idx =0; idx < TNumBytes; ++idx )
                mPadding[idx] = 0;
        }
    };
    struct ConvexHullDataT
    {
        CenterExtentsT mAABB{};//+0x20
        physx::PxVec3 m_center_of_mass{};//+0x38
        PxBitAndWord mNbEdges{};//
        uint8_t HullVerticesNb{};//+0x46
        uint8_t PolygonsNb{};//+0x47
        HullPolygonDataT* mPolygons{};//0x48

        const physx::PxVec3* getHullVertices() const //!< Convex hull vertices
        {
            const char* tmp = reinterpret_cast<const char*>(mPolygons);
            tmp += sizeof(HullPolygonDataT) * PolygonsNb;
            return reinterpret_cast<const physx::PxVec3*>(tmp);
        }

        const uint8_t* getVertexData8() const //!< Vertex indices indexed by hull polygons
        {
            const char* tmp = reinterpret_cast<const char*>(mPolygons);
            tmp += sizeof(HullPolygonDataT) * PolygonsNb;
            tmp += sizeof(physx::PxVec3) * HullVerticesNb;
            tmp += sizeof(uint8_t) * mNbEdges * 2;
            tmp += sizeof(uint8_t) * HullVerticesNb * 3;
            if (mNbEdges.isBitSet())
                tmp += sizeof(uint16_t) * mNbEdges * 2;
            return reinterpret_cast<const uint8_t*>(tmp);
        }

        const uint8_t* getIndexBuffer() const
        {

            int64_t v1;			// r10
            const char* result; // rax

            v1 = mNbEdges & 0x7FFF;
            result = reinterpret_cast<const char*>(mPolygons) + 15 * HullVerticesNb + 2 * v1;
            if ((mNbEdges & 0x8000u) != 0)
                result += 4 * v1;
            return reinterpret_cast<const uint8_t*>(result);
        }

        const uint8_t* getFacesByEdges8() const //!< for each edge, gives 2 adjacent polygons; used by convex-convex code to come up with all the convex' edge normals.
        {

            const char* tmp = reinterpret_cast<const char*>(mPolygons);
            tmp += 20 * PolygonsNb;
            tmp += 12 * HullVerticesNb;
            return reinterpret_cast<const uint8_t*>(tmp);
        }

        const uint8_t* getFacesByVertices8() const //!< for each edge, gives 2 adjacent polygons; used by convex-convex code to come up with all the convex' edge normals.
        {

            const char* tmp = reinterpret_cast<const char*>(mPolygons);
            tmp += 20 * PolygonsNb;
            tmp += 12 * HullVerticesNb;
            tmp += 1 * mNbEdges * 2;
            return reinterpret_cast<const uint8_t*>(tmp);
        }
    };

    struct PxConvexMeshT
    {
    };
    struct ConvexMeshT : PxConvexMeshT
    {
        //= ATTENTION! =====================================================================================
        // Changing the data layout of this class breaks the binary serialization format.  See comments for
        // PX_BINARY_SERIAL_VERSION.  If a modification is required, please adjust the getBinaryMetaData
        // function.  If the modification is made on a custom branch, please change PX_BINARY_SERIAL_VERSION
        // accordingly.
        //==================================================================================================
        char mPad[0x8]{};
        PxConcreteType mType{};
        PxBaseFlag mBaseFlags{};
        uint64_t mRefCountableVfptr{};
        int32_t mRefCount{};
        ConvexHullDataT HullData{};
        uint32_t mNb{};// ### PT: added for serialization. Try to remove later?
    };

    struct PxConvexMeshGeometryT : PxGeometryT
    {
        PxMeshScale Scale{};//!< The scaling transformation (from vertex space to shape space).
        ConvexMeshT* ConvexMesh{};//!< A reference to the convex mesh object.
        float mMaxMargin{};//!< Max shrunk amount permitted by PCM contact gen
        uint8_t mMeshFlags{};//!< Mesh flags.
        //char mFlagPad[0x3]{};
        PxPadding<3> paddingFromFlags;	//!< padding for mesh flags
    };

    // Possible optimization: align the whole struct to cache line
    struct TriangleMeshT
    {
        char mPad[0x8]{};//
        PxConcreteType mType{};
        PxBaseFlag mBaseFlags{};
        uint64_t mRefCountableVfptr{};
        int32_t mRefCount{};
        uint32_t mNbVertices{};//
        uint32_t mNbTriangles{};//!< 16 (<= 0xffff #vertices) or 32 bit trig indices (mNbTriangles * 3)
        // 16 bytes block
        // PT: WARNING: bounds must be followed by at least 32bits of data for safe SIMD loading
        physx::PxVec3* Vertices{};//
        void* mTriangles{};//
        CenterExtentsT mAABB{};//
        uint8_t* mExtraTrigData{};// PT: WARNING: bounds must be followed by at least 32bits of data for safe SIMD loading
        float mGeomEpsilon{};//!< see comments in cooking code referencing this variable
        /*
        low 3 bits (mask: 7) are the edge flags:
        b001 = 1 = ignore edge 0 = edge v0-->v1
        b010 = 2 = ignore edge 1 = edge v0-->v2
        b100 = 4 = ignore edge 2 = edge v1-->v2
        */
        uint8_t Flags{};//!< Flag whether indices are 16 or 32 bits wide
    };

    struct PxTriangleMeshGeometryT : PxGeometryT
    {
        PxMeshScale Scale{};//!< The scaling transformation.
        uint8_t mMeshFlags{};//!< Mesh flags.
        PxPadding<3> paddingFromFlags;	//!< padding for mesh flags
        TriangleMeshT* mTriangleMesh{};//!< A reference to the mesh object.
    };

    struct PxHeightFieldSampleT
    {

        int16_t mHeight{};
        PxBitAndByte mMaterialIndex0{};
        PxBitAndByte mMaterialIndex1{};
    };

    struct HeightFieldDataT
    {
        CenterExtentsT mAABB{};
        uint32_t Rows{};// PT: WARNING: don't change this member's name (used in ConvX)
        uint32_t Columns{};// PT: WARNING: don't change this member's name (used in ConvX)
        float mRowLimit{};// PT: to avoid runtime int-to-float conversions on Xbox
        float mColumnLimit{};// PT: to avoid runtime int-to-float conversions on Xbox
        float mNbColumns{};// PT: to avoid runtime int-to-float conversions on Xbox
        PxHeightFieldSampleT* mSamples{};// PT: WARNING: don't change this member's name (used in ConvX)
        float mThickness{};
        float mConvexEdgeThreshold{};
        uint16_t mFlags{};
        uint8_t mFormat{};
    };

    struct HeightFieldT
    {
        char mPad[0x8]{};
        PxConcreteType mType{};
        PxBaseFlag mBaseFlags{};
        uint64_t mRefCountableVfptr{};
        int32_t mRefCount{};
        HeightFieldDataT mData{};
        uint32_t mSampleStride{};
        uint32_t mNbSamples{};// PT: added for platform conversion. Try to remove later.
        float mMinHeight{};
        float mMaxHeight{};
        int32_t mModifyCount{};
        // methods
        void* mMeshFactory{};// PT: changed to pointer for serialization
    };

    struct PxHeightFieldGeometryT : PxGeometryT
    {
        HeightFieldT* mHeightField{};
        float HeightScale{};
        float RowScale{};
        float ColumnScale{};
        int8_t Flags{};
        PxPadding<3> paddingFromFlags;	//!< padding for mesh flags.
    };

    struct GeometryUnionT
    {

        union
        {
            void* alignment; // PT: Makes sure the class is at least aligned to pointer size. See DE6803.
            uint8_t box[16];
            uint8_t sphere[8];
            uint8_t capsule[12];
            uint8_t plane[4];
            uint8_t convex[64];
            uint8_t mesh[80];
            uint8_t heightfield[56];
            uint8_t invalid[4];
        } mGeometry;

        PxGeometryType getType() const { return reinterpret_cast<const PxGeometryT&>(mGeometry).mType; }
    };

    struct PxShapeCoreT
    {

        alignas(16) physx::PxTransform transform;
        float contactOffset;
        uint8_t mShapeFlags;			// !< API shape flags	// PT: TODO: use PxShapeFlags here. Needs to move flags to separate file.
        uint8_t mOwnsMaterialIdxMemory; // PT: for de-serialization to avoid deallocating material index list. Moved there from Sc::ShapeCore (since one byte was free).
        uint16_t materialIndex;
        GeometryUnionT geometry;
    };

    struct ShapeCoreT
    {

        FilterDataT QueryFilterData{};
        FilterDataT SimulationFilterData{};
        alignas(16) PxShapeCoreT mCore {};
        float mRestOffset{};

        PxGeometryType getGeometryType() const { return mCore.geometry.getType(); }
        const physx::PxTransform getShape2Actor() const { return mCore.transform; }
    };

    struct ShapeT
    {
        char mPad[0x30]{};
        uint64_t mScene{};
        uint32_t mControlState{};
        uint64_t mStreamPtr{};
        ShapeCoreT ShapeCore{};
        const PxGeometryT& GetGeometry() const { return reinterpret_cast<const PxGeometryT&>(ShapeCore.mCore.geometry.mGeometry); }
    };

    struct PxBounds3
    {
        physx::PxVec3 min, max;
    };


    // Pool of AABBs
    struct PruningPoolT
    {
        uint32_t mNbObjects;
        uint32_t mMaxNbObjects;
        PxBounds3* mWorldBoxes;
        PrunerPayload* mObjects;
    };

    //// PT: extended pruner structure. We might want to move the additional data to the pruner itself later.
    struct PrunerExtT
    {
        uint64_t mPruner;
        char mPad[0x24]{};
        uint32_t mTimestamp;
    };

    struct NpSceneT
    {
        char mPad[SQManager]{};//0x2568
        PrunerExtT exts[2];
    };

    struct ShapeDataT
    {
        ShapeT Shape{};
        BodyT Actor{};
        PxGeometryType mType{};
        uint8_t m_shape_flags{};
        PxMeshScale Scale{};
        PrunerPayload UniqueKey;

        // ConvexData
        ConvexMeshT ConvexMesh{};
        std::vector<HullPolygonDataT> polygons{};
        std::vector<uint8_t> ConvexIndices{};

        // TriangleData
        std::vector<uint32_t> Indices{};
        std::vector<uint16_t> SmallIndices{};
        TriangleMeshT TriangleMesh{};

        // ConvexData & TriangleData
        std::vector<physx::PxVec3> Vertices{};

        // HeightFieldData
        std::vector<PxHeightFieldSampleT> mSamples{};
        HeightFieldT mHeightField{};
    };

}// namespace physx


#endif // PX_STRUCTS_H
