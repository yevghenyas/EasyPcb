#include "leeconstrpathstrategy.h"

LeeConstrPathStrategy::LeeConstrPathStrategy(LEE_STRATEGY s):
       strategy(s)
{

}

vector<UniCoord> LeeConstrPathStrategy::constructLeePath(int ax,int ay,int bx,int by,
                                                         int x_l,int x_h,
                                                         int y_l,int y_h,
                                                         vector<vector<int> >& grid)
{
   if(strategy == LEE_STRATEGY::SHORTEST_PATH)
      return constructLeePathShortest(ax,ay,bx,by,
                                      x_l,x_h,
                                      y_l,y_h,
                                      grid);
   else
      return constructLeePathLowDensity(ax,ay,bx,by,
                                        x_l,x_h,
                                        y_l,y_h,
                                        grid);
}

vector<UniCoord> LeeConstrPathStrategy::constructLeePathShortest(int ax,int ay,int bx,int by,
                                                                 int x_l,int x_h,
                                                                 int y_l,int y_h,
                                                                 vector<vector<int> >& grid)
{

}

vector<UniCoord> LeeConstrPathStrategy::constructLeePathLowDensity(int ax,int ay,int bx,int by,
                                                                   int x_l,int x_h,
                                                                   int y_l,int y_h,
                                                                   vector<vector<int> >& grid)
{

}

double LeeConstrPathStrategy::calculateDensForCell(vector<vector<ITEM_ID>>& grid,int xi,int yj,
                                                   bool& bOccupied)
{
   auto minx = xi - cellNumber/2;
   auto maxx = xi + cellNumber/2;
   auto miny = yj - cellNumber/2;
   auto maxy = yj + cellNumber/2;
   if(minx < 0)
      minx = 0;
   if(toVecInd<int>(maxx) > grid.at(0).size())
      maxx = static_cast<int>(grid.at(0).size());
   if(miny < 0)
      miny = 0;
   if(toVecInd<int>(maxy) > grid.size())
      maxy = static_cast<int>(grid.size());

   auto sum = 0.0;
   for(int i = minx ; i < maxx ; ++i)
   {
      for(int j = miny ; j < maxy ; ++j)
      {
         if(grid[toVecInd<int>(j)][toVecInd<int>(i)] < EMPTY)
            ++sum;
      }
   }
   auto val = WALL - grid[toVecInd<int>(yj)][toVecInd<int>(xi)];
//   if(grid[toVecInd<int>(yj)][toVecInd<int>(xi)] < EMPTY &&
//           m_pConnectedIDs->find(val) == m_pConnectedIDs->end())
//       bOccupied = true;
   return sum/(maxx-minx)/(maxy-miny);
}


int LeeConstrPathStrategy::calculateStepNum2(int ax,int ay,int& bx,int& by, //starting and ending points
                                            int x_min, //input x min index in grid to search for best stepnum
                                            int x_max, //input x max index in grid to search for best stepnum
                                            int y_min, //input y min index in grid to search for best stepnum
                                            int y_max//input y max index in grid to search for best stepnum
                                            )
{
   auto& curLayerGrid = m_pLayerToLayout->at(layerCurrent);
   auto shortDist = static_cast<double>(std::hypot(abs(static_cast<int>(bx-ax)),abs(static_cast<int>(by-ay))));
   auto min = static_cast<double>(curLayerGrid.size() * curLayerGrid.at(0).size()); //initial min value
   auto minIndX = bx;
   auto minIndY = by;
   auto bMinValReady = false;
   for(auto i = x_min; i < x_max; ++i)
   {
      for(int j = y_min; j < y_max; ++j)
      {
         if(curLayerGrid[toVecInd<int>(j)][toVecInd<int>(i)] > 0)
         {
            auto dens = 0.0;
            auto bOccupied = false;
            if(layerNext != BOARD_LEVEL_ID::LEVEL_NONE)
            {
               dens = calculateDensForCell(m_pLayerToLayout->at(layerNext),i,j,bOccupied);
               if(bOccupied)
                  continue;
            }
            else
               dens = static_cast<double>(getDensity(j,i));
            //handle here the case when dens == 0
            // insert code here
            //
            auto partOfDist = static_cast<double>(std::hypot(abs(static_cast<int>(bx-i)),abs(static_cast<int>(by-j))));
            if(min > partOfDist/shortDist/2 + dens)
            {
               min = partOfDist/shortDist/2 + dens;
               minIndX = i;
               minIndY = j;
               bMinValReady = true;
            }
         }
      }
   }
   if(!bMinValReady)
   {
      minIndX = ax;
      minIndY = ay;
   }
   cout<<"calcstepnum2 summary"<<endl;
   cout<<"x_min="<<x_min<<" x_max="<<x_max<<endl;
   cout<<"y_min="<<y_min<<" y_max="<<y_max<<endl;
   bx = minIndX;
   by = minIndY;
   cout<<"bx="<<bx<<" by="<<by<<endl;
   cout<<"calcstepnum2 end"<<endl;
   return m_pLayerToLayout->at(layerCurrent)[toVecInd<int>(minIndY)][toVecInd<int>(minIndX)];
}

int LeeConstrPathStrategy::calculateStepNum(VecIndex ax, VecIndex ay, VecIndex& bx, VecIndex& by,
                                            int x_l, int x_h, int y_l, int y_h,
                                            vector<vector<ITEM_ID> > &grid)
{
   using GridIndex = std::vector<ITEM_ID> ::size_type;
   auto step_num_partial = 0;
   auto sizeY = grid.size();
   auto sizeX = grid.at(0).size();
   auto l = std::hypot(sizeX,sizeY);
   if(strategy == LEE_STRATEGY::SHORTEST_PATH)
   {
      //try to construct the part of the shortest path
      auto min_l = std::hypot(abs(static_cast<int>(bx-ax)),abs(static_cast<int>(by-ay)));
      auto min_x = ax;
      auto min_y = ay;
      //it may happen in some cases that the shortest path
      //consists of one cell. i.e. there is no path
      //because other connectors occupy nearest cells
      //for this case we use step_num_partial
      for(auto indexX = x_l; indexX <= x_h; ++indexX)
      {
         for(auto indexY = y_l; indexY <= y_h; ++indexY)
         {
            if(grid[toVecInd<int>(indexY)][toVecInd<int>(indexX)] > 0)
            {
//               cout<<"grid[indexY][indexX]="<<grid[indexY][indexX]<<endl;
               auto temp = std::hypot(abs(static_cast<int>(bx - indexX)),abs(static_cast<int>(by - indexY)));
               if(temp < min_l)
               {
                  min_l = temp;
                  min_x = indexX;
                  min_y = indexY;
                  step_num_partial = grid[toVecInd<int>(indexY)][toVecInd<int>(indexX)];
               }
            }
         }
      }
      bx = min_x;
      by = min_y;
   }
   else
   {
      if(pDensity == nullptr)
      {
         cout<<"Copper density is null"<<endl;
         throw std::logic_error{"Copper density is null"};
      }
      auto minDensity = (*pDensity)[ay/cellNumber][ax/cellNumber];
      auto min = static_cast<float>(std::hypot(abs(static_cast<int>(bx-ax)),abs(static_cast<int>(by-ay))))/
              static_cast<float>(l) + minDensity;

      auto min_x = ax;
      auto min_y = ay;
      for(auto indexX = x_l; indexX <= x_h; ++indexX)
      {
         for(auto indexY = y_l; indexY <= y_h; ++indexY)
         {
            if(grid[toVecInd<int>(indexY)][toVecInd<int>(indexX)] > 0)
            {
//               cout<<"grid[indexY][indexX]="<<grid[indexY][indexX]<<endl;
               auto ix = indexX/cellNumber;
               auto iy = indexY/cellNumber;
               auto copperDens = getDensity(ix,iy);
               auto l_ratio = static_cast<float>(std::hypot(abs(static_cast<int>(bx) - indexX),
                                                            abs(static_cast<int>(by) - indexY))
                                                 )/static_cast<float>(l);
               auto temp = l_ratio + copperDens;
               if(temp < min)
               {
                  min = temp;
                  min_x = indexX;
                  min_y = indexY;
                  step_num_partial = grid[toVecInd<int>(indexY)][toVecInd<int>(indexX)];
                  cout<<"****************min l_ratio="<<l_ratio<<" density="<<copperDens<<endl;
               }
            }
         }
      }
      bx = min_x;
      by = min_y;
   }
   return step_num_partial;
}

float LeeConstrPathStrategy::getDensity(int ix,int iy)
{
   auto x = toVecInd<int>(ix);
   auto y = toVecInd<int>(iy);
   float density = (*pDensity)[y][x] * 4;
   if(iy + 1 < static_cast<int>(pDensity->size()))
      density += (*pDensity)[y + 1][x] * 2;
   if(iy - 1 >= 0)
      density += (*pDensity)[y - 1][x] * 2;
   if(ix + 1 < static_cast<int>(pDensity->at(0).size()))
      density += (*pDensity)[y][x + 1] * 2;
   if(ix - 1 >= 0)
      density += (*pDensity)[y][x - 1] * 2;

   return density;
}
