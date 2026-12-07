#ifndef PCBAUTOCONSTRUCTOR_H
#define PCBAUTOCONSTRUCTOR_H

#include <vector>
#include <map>
#include "common.h"
#include "smartptr.h"
#include "boardlayerswrapper.h"
#include "leeconstrpathstrategy.h"

using VecLayerInrementer = std::vector<BoardLayer>::size_type;
using PcbLayoutVec = vector<vector<ITEM_ID> >;
using VecIdsInc = std::vector<int>::size_type;
using ConMap = map<BOARD_LEVEL_ID,vector<SmartPtr<GraphicalItem>>>;
using ConstructedLayer = multimap<QString,SmartPtr<GraphicalItem>>;


#include "boardlayerswrapper.h"

constexpr int OperationAborted = 20;

class PcbAutoConstructor
{
    QWidget *m_parent{nullptr};
    const float fConWidth;
    const int iIterNum;
    const vector<BOARD_LEVEL_ID> layers;
    std::mutex dataM;
    bool bDataReady{false};
    char autoStr[256];
    short progrValue{0};
    std::atomic<bool> continueProcess{true};
    std::atomic<short> progrCounter{0};

    int selectBestFromPartial(vector<vector<UniCoord> >& res , int x,int y);
    void inline clearBoard(PcbLayoutVec& board,bool bCompletely);

public:
    PcbAutoConstructor(QWidget *p,const float fConWidth,
                       const vector<BOARD_LEVEL_ID>& l,
                       int iNum);

    vector<BOARD_LEVEL_ID> prepareLayersForAuto(ConMap& simleVcCons,
                         ConMap& dualVcCons);

    void constructPcbLayout(BoardLayersWrapper& boardLayers,                                 //input
                                                ConMap& simleVcCons,                         //input
                                                ConMap& dualVcCons,                          //input
                                                const int w,const int h,                     //input
                                                ConstructedLayer& result,//output
                                                map<ITEM_ID,vector<SmartPtr<GraphicalItem>>>& mapOfMultiplates,//output
                                                set<ITEM_ID>& idOfSuccVcCons //output
                                                 );

    void constructPcbLayout2(BoardLayersWrapper& boardLayers,                                 //input
                                                vector<SmartPtr<GraphicalItem>>& simpleVcCons,//input
                                                const int w,const int h,                      //input
                                                ConstructedLayer& result,//output
                                                map<ITEM_ID,vector<SmartPtr<GraphicalItem>>>& mapOfMultiplates,//output
                                                set<ITEM_ID>& idOfSuccVcCons //output
                                                 );


    int constructPcbLayoutInternal(BoardLayersWrapper& boardLayers,                                 //input
                                                ConMap& simleVcCons,                         //input
                                                ConMap& dualVcCons,                          //input
                                                const int w,const int h,                     //input
                                                ConstructedLayer& result,//output
                                                map<ITEM_ID,vector<SmartPtr<GraphicalItem>>>& mapOfMultiplates,//output
                                                set<ITEM_ID>& idOfSuccVcCons //output
                                               );
    int constructPcbLayoutInternal2(BoardLayersWrapper& boardLayers,                                 //input
                                    vector<SmartPtr<GraphicalItem>>& simpleVcCons,//input
                                    const int w,const int h,                     //input
                                    ConstructedLayer& result,//output
                                    map<ITEM_ID,vector<SmartPtr<GraphicalItem>>>& mapOfMultiplates,//output
                                    set<ITEM_ID>& idOfSuccVcCons //output
                                   );

    ConstructedLayer constructOneLayer(BoardLayer& boardLayer,
                                                           vector<SmartPtr<GraphicalItem>>& vcCons,
                                                           ConstructedLayer& createdItems,
                                                           PcbLayoutVec& m,LeeConstrPathStrategy& strategyClass,
                                       bool bProducePartial = false);
    template <typename Container>
    bool fillPcb(PcbLayoutVec& m,Container* items,set<ITEM_ID>& ids,VecIdsInc ln,VecIdsInc cl,BOARD_LEVEL_ID layer = LEVEL_ALL);
    void createPointsForLineFromLeePath(vector<PointF>& points,
                                                   vector<UniCoord>& pxy);
    void createPointsForLineFromLeePath(vector<PointF>& points,
                                        vector<UniCoord>& px,
                                        vector<UniCoord>& py,
                                        int len);
    SmartPtr<GraphicalItem> createMultiplateForConnector(SmartPtr<GraphicalItem>& con,BOARD_LEVEL_ID baseLayer);
    bool checkCell(vector<vector<int> >& grid,
                   vector<UniCoord> *v,
                   int step_num,
                   VecIndex& j,
                   VecIndex xi, VecIndex yi,
                   VecIndex bx, VecIndex by,
                   const set<ITEM_ID>& ids);
/*
    map<string,ITEM_ID> checkCellForConnectedItems(PcbLayoutVec& m,
                                    map<int,SmartPtr<GraphicalItem>>& itemsMap,
                                    BoardLayersWrapper& boardLayers);
*/
    void checkCellForConnectedItems(PcbLayoutVec& m,
                                    map<int,SmartPtr<GraphicalItem>>& itemsMap,
                                    BoardLayersWrapper& boardLayers,set<ITEM_ID>& ids);
    bool lee(vector<vector<int> >& grid,
             int W,int H, //grid dimemsions
             VecIndex ax, VecIndex ay, VecIndex bx, VecIndex by, //start and end coordinates
             int& len, //resulting length of found way
             vector<UniCoord>& v0,
             vector<UniCoord>& v1,
             set<ITEM_ID> ids //ids of connectors we need to find way from...to
                    );
    //cycle based version of lee algotithm
    vector<UniCoord> lee(vector<vector<int> >& grid,
        VecIndex ax, VecIndex ay, // start and
        VecIndex bx, VecIndex by, // end coordinates
        set<ITEM_ID> ids,LeeConstrPathStrategy& strategyClass,
                         bool& bReturnPartial);

    //calculates copper density per number of cells
    vector<vector<float> > calculateCopperDensity(int cellNumber,PcbLayoutVec& vec);
};

#endif // PCBAUTOCONSTRUCTOR_H
