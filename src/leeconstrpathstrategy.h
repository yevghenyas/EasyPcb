#ifndef LEECONSTRPATHSTRATEGY_H
#define LEECONSTRPATHSTRATEGY_H

#include "common.h"



class LeeConstrPathStrategy
{
   LEE_STRATEGY strategy{LEE_STRATEGY::SHORTEST_PATH};
   vector<vector<float>> *pDensity{nullptr};
   BOARD_LEVEL_ID layerCurrent{BOARD_LEVEL_ID::LEVEL_NONE};
   BOARD_LEVEL_ID layerNext{BOARD_LEVEL_ID::LEVEL_NONE};
   map<BOARD_LEVEL_ID,vector<vector<ITEM_ID> > > *m_pLayerToLayout{nullptr};
   set<ITEM_ID> *m_pConnectedIDs{nullptr};
   vector<UniCoord> constructLeePathShortest(int ax,int ay,int bx,int by,
                                             int x_l,int x_h,
                                             int y_l,int y_h,
                                             vector<vector<ITEM_ID>>& grid);
   vector<UniCoord> constructLeePathLowDensity(int ax,int ay,int bx,int by,
                                               int x_l,int x_h,
                                               int y_l,int y_h,
                                               vector<vector<ITEM_ID>>& grid);
   double calculateDensForCell(vector<vector<ITEM_ID>>& grid, //grid of Pcb layout
                               int xi, // coord x
                               int yj, // coord y
                               bool& bOccupied //is it occupied by an item?
                               );
public:

   const static int cellNumber{10};

   LeeConstrPathStrategy(LEE_STRATEGY s);
   vector<UniCoord> constructLeePath(int ax,int ay,int bx,int by,
                                     int x_l,int x_h,
                                     int y_l,int y_h,
                                     vector<vector<ITEM_ID>>& grid);

   int calculateStepNum(VecIndex ax, VecIndex ay, VecIndex& bx, VecIndex& by,
                        int x_l,int x_h,
                        int y_l,int y_h,
                        vector<vector<ITEM_ID>>& grid);

   int calculateStepNum2(int ax,int ay,int& bx,int& by, //starting and ending points
                                               int x_min, //input x min index in grid to search for best stepnum
                                               int x_max, //input x max index in grid to search for best stepnum
                                               int y_min, //input y min index in grid to search for best stepnum
                                               int y_max //input y max index in grid to search for best stepnum
                                               );

   void setDensity(vector<vector<float>> *dens){pDensity = dens;}
   void setStrategy(LEE_STRATEGY s){strategy = s;}
   float getDensity(int ix,int iy);
   bool isDensitySet(){return pDensity != nullptr;}
   void setLayerCurrent(BOARD_LEVEL_ID l){layerCurrent = l;}
   void setLayerNext(BOARD_LEVEL_ID l){layerNext = l;}
   vector<vector<ITEM_ID> >* getLayerNext(){return &m_pLayerToLayout->at(layerNext);}
   void setLayout(map<BOARD_LEVEL_ID,vector<vector<ITEM_ID> > > *p){m_pLayerToLayout = p;}
   void setIDsConnected(set<ITEM_ID>* pIds){m_pConnectedIDs = pIds;}
};

#endif // LEECONSTRPATHSTRATEGY_H
