#include "pcbautoconstructor.h"
#include "autodlg.h"
#include "qprogressdialog.h"
#include "multiplategraphicalitem.h"
#include "itemsfactory.h"
#include <future>
using namespace std::chrono;

//#define _VIZUALIZE

PcbAutoConstructor::PcbAutoConstructor(QWidget *p,const float fWidth,
                                       const vector<BOARD_LEVEL_ID>& l,
                                       int iNum)
                                       : m_parent(p),fConWidth(fWidth),layers(l),
                                         iIterNum(iNum)
{

}


vector<BOARD_LEVEL_ID> PcbAutoConstructor::prepareLayersForAuto(ConMap& simpleVcCons,
                     ConMap& )
{
   vector<BOARD_LEVEL_ID> levels;

   if(simpleVcCons.find(BOARD_LEVEL_ID::LEVEL_A) != simpleVcCons.end())
      levels.push_back(BOARD_LEVEL_ID::LEVEL_A);

   if(simpleVcCons.find(BOARD_LEVEL_ID::LEVEL_F) != simpleVcCons.end())
      levels.push_back(BOARD_LEVEL_ID::LEVEL_F);

   if(simpleVcCons.find(BOARD_LEVEL_ID::LEVEL_B) != simpleVcCons.end())
      levels.push_back(BOARD_LEVEL_ID::LEVEL_B);

   if(simpleVcCons.find(BOARD_LEVEL_ID::LEVEL_C) != simpleVcCons.end())
      levels.push_back(BOARD_LEVEL_ID::LEVEL_C);

   if(simpleVcCons.find(BOARD_LEVEL_ID::LEVEL_D) != simpleVcCons.end())
      levels.push_back(BOARD_LEVEL_ID::LEVEL_D);

   if(simpleVcCons.find(BOARD_LEVEL_ID::LEVEL_E) != simpleVcCons.end())
      levels.push_back(BOARD_LEVEL_ID::LEVEL_E);

   auto comp = [&simpleVcCons](const BOARD_LEVEL_ID& a,
           const BOARD_LEVEL_ID& b)
           {
              if ( (a == BOARD_LEVEL_ID::LEVEL_A && b == BOARD_LEVEL_ID::LEVEL_F) ||
                   (b == BOARD_LEVEL_ID::LEVEL_A && a == BOARD_LEVEL_ID::LEVEL_F))
              {
                 auto sizeA = simpleVcCons.find(BOARD_LEVEL_ID::LEVEL_A)->second.size();
                 auto sizeF = simpleVcCons.find(BOARD_LEVEL_ID::LEVEL_F)->second.size();
                 return a == BOARD_LEVEL_ID::LEVEL_A ? sizeA > sizeF : sizeF > sizeA;
              }
              else if(a == BOARD_LEVEL_ID::LEVEL_A || a == BOARD_LEVEL_ID::LEVEL_F)
              {
                 return true;
              }
              else if(b == BOARD_LEVEL_ID::LEVEL_A || b == BOARD_LEVEL_ID::LEVEL_F)
              {
                 return false;
              }
              else
              {
                 auto sizeA = simpleVcCons.find(a)->second.size();
                 auto sizeB = simpleVcCons.find(b)->second.size();
                 return sizeA > sizeB;
              }
           };


   std::sort(levels.begin(),levels.end(),comp);
   return levels;
}
//map<string,ITEM_ID> PcbAutoConstructor::checkCellForConnectedItems(PcbLayoutVec& m,map<int,SmartPtr<GraphicalItem>>& itemsMap,
//                                                    BoardLayersWrapper& boardLayers)

void PcbAutoConstructor::checkCellForConnectedItems(PcbLayoutVec& m,map<int,SmartPtr<GraphicalItem>>& itemsMap,
                                                    BoardLayersWrapper& boardLayers,set<ITEM_ID>& ids)
{
//   map<string,ITEM_ID> ids;
   for(auto& item:itemsMap)
   {
      auto coordX = item.second->abs_x();
      auto coordY = item.second->abs_y();
      //find position in m
      auto pt = getCellCoordForPoint(coordX,coordY,fConWidth);
      auto startX = pt.x() - 1;
      auto startY = pt.y() - 1;
      auto endX = pt.x() + 1;
      auto endY = pt.y() + 1;
      auto bContinue = true;
      auto val = WALL - item.second->getID();
      for(int k = 1; k < 25 && bContinue;++k )
      {
         for(auto i = startX ; i < endX ; ++i)
         {
            for(auto j = startY ; j < endY ; ++j)
            {
               PcbLayoutVec::size_type ix = static_cast<PcbLayoutVec::size_type>(i);
               PcbLayoutVec::size_type jy = static_cast<PcbLayoutVec::size_type>(j);
               ITEM_ID valPrev = WALL - m[jy][ix];
               if(m[jy][ix] < WALL && m[jy][ix] != val && item.second->isPointInF(fConWidth * i,fConWidth * j ,item.second->getLevel()))
               {
//                  ids[UniCoord::toString(ix,jy)] = m[jy][ix];
                  if(ids.find(valPrev) == ids.end())
                  {
                     ids.insert(valPrev);
                     cout<<"Inserted = "<<valPrev<<endl;
                  }
               }
               else if(m[jy][ix] < WALL && m[jy][ix] != val &&
                       (ids.find(WALL - m[jy - 1][ix]) != ids.end() ||
                        ids.find(WALL - m[jy][ix - 1]) != ids.end() ||
                        ids.find(WALL - m[jy + 1][ix]) != ids.end() ||
                        ids.find(WALL - m[jy][ix + 1]) != ids.end()))
               {
//                  ids[UniCoord::toString(ix,jy)] = m[jy][ix];
                  if(ids.find(valPrev) == ids.end() )
                  {
                     ids.insert(valPrev);
                     cout<<"Inserted = "<<valPrev<<endl;
                  }
               }
            }
         }
         bContinue = false;
         if(startX > 1)
         {
            --startX;
            bContinue = true;
         }
         if(startY > 1)
         {
            --startY;
            bContinue = true;
         }
         if(endX < static_cast<int>(m.at(0).size() - 1))
         {
            ++endX;
            bContinue = true;
         }
         if(endY < static_cast<int>(m.size() - 1))
         {
            ++endY;
            bContinue = true;
         }
      }
   }
}

//m - pcb layout grid for a layer
//items - items in this layer
//ids - ids of items the vcCon is connected to

template <typename Container>
bool PcbAutoConstructor::fillPcb(PcbLayoutVec& m,Container* items,set<ITEM_ID>& ids,
                         VecIdsInc ,VecIdsInc ,BOARD_LEVEL_ID layer)
{
    using PcbVectorIndex = std::vector<ITEM_ID>::size_type;
//    auto layerId = BOARD_LEVEL_ID::LEVEL_A;
    for(auto& item:*items)
    {

//       if(ids.find(item.second->getID()) != ids.end())
//          continue;
       PointF top;
       PointF bottom;
       auto& p = item.second;
       GenericGraphicalItemsContainer *pc = nullptr;
       float fWidth = fConWidth;
       auto lambda = [fWidth,&top,&bottom,ids](GraphicalItem *item,PcbLayoutVec& pcb)
       {
          cout<<typeid (item).name()<<endl;
          PointF pt = item->getArea();
          float x = item->abs_x();
          float y = item->abs_y();
          PointF topCoord{x - pt.x()/2,y - pt.y()/2};
          PointF bottCoord{x + pt.x()/2,y + pt.y()/2};
          QPoint topCell = getCellCoordForPoint(topCoord,fWidth);
          QPoint bottomCell = getCellCoordForPoint(bottCoord,fWidth);
          auto topIndexX = static_cast<PcbVectorIndex>(topCell.x());
          auto topIndexY = static_cast<PcbVectorIndex>(topCell.y());
          auto botIndexX = static_cast<PcbVectorIndex>(bottomCell.x());
          if(botIndexX > pcb.at(0).size() - 1)
              botIndexX = pcb.at(0).size() - 1;
          auto botIndexY = static_cast<PcbVectorIndex>(bottomCell.y());
          if(botIndexY > pcb.size() - 1)
              botIndexY = pcb.size() - 1;
          for(PcbVectorIndex i = topIndexX; i <= botIndexX; ++i)
          {
             for(PcbVectorIndex j = topIndexY; j <= botIndexY; ++j)
             {
                top.setX(i * fWidth);
                top.setY(j * fWidth);
                bottom.setX(top.x() + fWidth);
                bottom.setY(top.y() + fWidth);
                ITEM_ID id = item->isRectOccupied(top,bottom);
                //in case the cell is already occupied see if it has connectors connected
                if(id != ID_NONE)
                {
                   if(pcb[j][i] < WALL)
                   {
                      auto iter = ids.find(WALL - pcb[j][i]);
                      if(iter == ids.end())
                      {
                         iter = ids.find(id);
                         if(iter != ids.end())
                         {
                            pcb[j][i] = WALL - *iter;
                         }
                      }
                  }
                  else
                  {
                     pcb[j][i] = WALL - id;
                  }
               }
               else if(!(pcb[j][i] < WALL))
                  pcb[j][i] = ID_NONE;
             }
          }
       };
       if((pc = dynamic_cast<GenericGraphicalItemsContainer*>(p.get())) != nullptr)
       {
          auto children = pc->getChildren();
          for(auto& ch:*children)
             if(ch->getLevel() == layer)
                lambda(ch.get(),m);
       }
       else
       {
          auto itemLayer = item.second->getLevel();
          if(layer == LEVEL_ALL || itemLayer == layer)
             lambda(item.second.get(),m);
       }
   }
   return false;
}

void PcbAutoConstructor::clearBoard(PcbLayoutVec& board,bool bCompletely)
{
   for(VecIdsInc ln = 0; ln < board.size(); ++ln)
   {
      for(VecIdsInc cl = 0; cl < board[0].size(); ++cl)
      {
         if(bCompletely || board[ln][cl] > 0)
            board[ln][cl] = ID_NONE;
      }
   }
}

void PcbAutoConstructor::createPointsForLineFromLeePath(vector<PointF>& points,
                                               vector<UniCoord>& px,
                                               vector<UniCoord>& py,
                                               int length)
{
    unsigned len = static_cast<unsigned>(length);
    points.push_back(PointF(px[0].pos * fConWidth + fConWidth/2,
                     py[0].pos * fConWidth + fConWidth/2));
    int dif = abs((px[1].pos - px[0].pos) * 2) + abs(py[1].pos - py[0].pos);
    for(VecIdsInc index = 1;
        index < static_cast<unsigned int>(len); ++index)
    {
       int dif_part1 = px[index].pos - px[index - 1].pos;
       int dif_part2 = py[index].pos - py[index - 1].pos;
       if(((abs(dif_part1 * 2) + abs(dif_part2)) != dif)
               || index ==static_cast<unsigned int>(len - 1))
       {
          dif = (abs(dif_part1 * 2) + abs(dif_part2));
          points.push_back(PointF(px[index - 1].pos * fConWidth + fConWidth/2,
                           py[index - 1].pos * fConWidth + fConWidth/2));

          px[index - 1] = -1;
          py[index - 1] = -1;
       }

    }
    points.push_back(PointF(px[len - 1].pos * fConWidth + fConWidth/2,
                     py[len - 1].pos * fConWidth + fConWidth/2));
}

void PcbAutoConstructor::createPointsForLineFromLeePath(vector<PointF>& points,
                                               vector<UniCoord>& pxy)
{
    auto len = pxy.size();
//    for(size_t i = 0; i < len; ++i)
//        if(pxy[i].coord.x < 0 || pxy[i].coord.x < 0)
//            cout<<"negative coord"<<endl;
    points.push_back(PointF(pxy[0].coord.x * fConWidth + fConWidth/2,
                     pxy[0].coord.y * fConWidth + fConWidth/2));
    if(len == 1)
       return; //no need to continue
    int dif = abs((pxy[1].coord.x - pxy[0].coord.x) * 2) + abs(pxy[1].coord.y - pxy[0].coord.y);
    for(VecIdsInc index = 1;
        index < static_cast<unsigned int>(len); ++index)
    {
       int dif_part1 = pxy[index].coord.x - pxy[index - 1].coord.x;
       int dif_part2 = pxy[index].coord.y - pxy[index - 1].coord.y;
       if(((abs(dif_part1 * 2) + abs(dif_part2)) != dif)
               || index ==static_cast<unsigned int>(len - 1))
       {
          dif = (abs(dif_part1 * 2) + abs(dif_part2));
          points.push_back(PointF(pxy[index - 1].coord.x * fConWidth + fConWidth/2,
                           pxy[index - 1].coord.y * fConWidth + fConWidth/2));

       }

    }
    points.push_back(PointF(pxy[len - 1].coord.x * fConWidth + fConWidth/2,
                     pxy[len - 1].coord.y * fConWidth + fConWidth/2));
}


//checks the cells if it matches the criteria and marks it apropriately
bool PcbAutoConstructor::checkCell(vector<vector<int> >& grid,
               vector<UniCoord>* v,
               int step_num,
               VecIndex& j,
               VecIndex xi, VecIndex yi,
               VecIndex bx, VecIndex by,
               const set<ITEM_ID>& ids)
{
   bool bFound = false;

   if(grid[yi][xi] == WALL)
       return bFound;

   if(grid[yi][xi] == EMPTY || (grid[yi][xi] < WALL &&
       ids.find(WALL - grid[yi][xi]) != ids.end()))
   {

      //check if close to this cell is not occupied by other items
      if(xi > 0)
         if(grid[yi][xi - 1] == WALL || (grid[yi][xi - 1] < WALL &&
              ids.find(WALL - grid[yi][xi - 1]) == ids.end()))
         {
//         cout << "grid[yi][xi - 1]=" << grid[yi][xi - 1]<<endl;
           return false;
         }
      //check if close to this cell is not occupied by other items
      if(yi > 0)
         if(grid[yi - 1][xi] == WALL || (grid[yi - 1][xi] < WALL &&
              ids.find(WALL - grid[yi - 1][xi]) == ids.end()))
         {
//           cout << "grid[yi - 1][xi]=" << grid[yi - 1][xi]<<endl;
            return false;
         }

      auto sizeY = grid.size();
      auto sizeX = grid.at(0).size();

      //check if close to this cell is not occupied by other items
      if(xi < sizeX - 1)
         if(grid[yi][xi + 1] == WALL || (grid[yi][xi + 1] < WALL &&
              ids.find(WALL - grid[yi][xi + 1]) == ids.end()))
         {
//         cout << "grid[yi][xi + 1]=" << grid[yi][xi + 1]<<endl;
            return false;
         }

      //check if close to this cell is not occupied by other items
      if(yi < sizeY - 1)
         if(grid[yi + 1][xi] == WALL || (grid[yi + 1][xi] < WALL &&
              ids.find(WALL - grid[yi + 1][xi]) == ids.end()))
         {
//            cout << "grid[yi + 1][xi]=" << grid[yi + 1][xi]<<endl;
            return false;
         }

   //now add the cell to list and mark the pcb appropriately
   if(j == v->size() - 1)
   {
      cout<< "Check cell Exception"<<endl;
      throw logic_error("the memory for vector is exceeded");
   }
   grid[yi][xi] = step_num;
   v->at(j++) = UniCoord(static_cast<char16_t>(xi),
                         static_cast<char16_t>(yi));
   if(xi == bx && yi == by)
      bFound = true;
   }
   return bFound;
}

vector<UniCoord> PcbAutoConstructor::lee(vector<vector<int> >& grid,
    VecIndex ax, VecIndex ay, // start and
    VecIndex bx, VecIndex by, // end coordinates
    set<ITEM_ID> ids,//ids of items in cells that should be interpreted as empty
    LeeConstrPathStrategy& strategyClass, //strategy for selecting next point on another layer
    bool& bReturnPartial) //indicates that even not completed path should be returned
{
   bool bFound = false;
   vector<UniCoord> result;
   VecIndex x_l = ax;
   VecIndex x_h = ax;
   VecIndex y_l = ay;
   VecIndex y_h = ay;
   auto sizeY = grid.size();
   auto sizeX = grid.at(0).size();
   size_t  step_num = 0;
   auto bContinue = true;
   grid[ay][ax] = static_cast<int>(step_num);
   cout<<"ax="<<ax<<" ay="<<ay<<" bx="<<bx<<" by="<<by<<endl;
   auto vv = 0;
   while (true)
   {    
      for(auto indexX = x_l; indexX <= x_h; ++indexX)
      {
         for(auto indexY = y_l; indexY <= y_h; ++indexY)
         {
//            if(indexX == bx && indexY == by)
//            {
//               cout<<"found grid[indexY][indexX]="<<WALL - grid[indexY][indexX]<<endl;
//            }
            if(grid[indexY][indexX] == static_cast<int>(step_num) - 1)
            {
               if(indexX == bx && indexY == by)
               {
                  step_num = static_cast<size_t>(grid[by][bx]);
                  bFound = true;
               }

               auto l = [&grid,&ids,sizeX,sizeY](size_t ix,size_t iy){
                  //check if the cells close to this on are not occupied by other items
                  if(ix > 1)
                     if(grid[iy][ix - 1] < WALL && ids.find(WALL - grid[iy][ix - 1]) == ids.end())
                        return false;
                  if(iy > 1)
                     if(grid[iy - 1][ix] < WALL && ids.find(WALL - grid[iy - 1][ix]) == ids.end())
                        return false;

                  if(ix < sizeX - 1)
                     if(grid[iy][ix + 1] < WALL && ids.find(WALL - grid[iy][ix + 1]) == ids.end())
                        return false;

                  if(iy < sizeY - 1)
                     if(grid[iy + 1][ix] < WALL && ids.find(WALL - grid[iy + 1][ix]) == ids.end())
                        return false;

                  return true;
               };
               //mark cells after checks with step_num
               if(indexX > 0)
               {
//                     cout<<"WALL - grid[indexY][indexX - 1]) "<<WALL - grid[indexY][indexX - 1]<<endl;
                  bool bInConItem = (grid[indexY][indexX - 1] < WALL &&
                          ids.find(WALL - grid[indexY][indexX - 1]) != ids.end());
                  if(bInConItem || (grid[indexY][indexX - 1] == EMPTY &&
                                    l(indexX - 1,indexY)))
                  {
//                   cout << "grid[yi][xi - 1]=" << grid[yi][xi - 1]<<endl;
                     grid[indexY][indexX - 1] = static_cast<int>(step_num);
                     bContinue = true;
                  }
               }
               if(indexY > 0)
               {
//                     cout<<"WALL - grid[indexY - 1][indexX]) "<<WALL - grid[indexY - 1][indexX]<<endl;
                  bool bInConItem = (grid[indexY - 1][indexX] < WALL &&
                           ids.find(WALL - grid[indexY - 1][indexX]) != ids.end());

                  if(bInConItem || (grid[indexY - 1][indexX] == EMPTY &&
                       l(indexX,indexY - 1)))
                  {
//                     cout << "grid[yi - 1][xi]=" << grid[yi - 1][xi]<<endl;
                     grid[indexY - 1][indexX] = static_cast<int>(step_num);
                     bContinue = true;
                  }
               }
               if(indexX < sizeX - 1)
               {
//                     cout<<"WALL - grid[indexY][indexX + 1]) "<<WALL - grid[indexY][indexX + 1]<<endl;
                  bool bInConItem = (grid[indexY][indexX + 1] < WALL &&
                           ids.find(WALL - grid[indexY][indexX + 1]) != ids.end());

                  if( bInConItem || (grid[indexY][indexX + 1] == EMPTY &&
                                       l(indexX + 1,indexY)))
                  {
           //        cout << "grid[yi][xi + 1]=" << grid[yi][xi + 1]<<endl;
                     grid[indexY][indexX + 1] = static_cast<int>(step_num);
                     bContinue = true;
                  }
               }

               if(indexY < sizeY - 1)
               {
//                     cout<<"WALL - grid[indexY + 1][indexX]) "<<WALL - grid[indexY + 1][indexX]<<endl;
                  bool bInConItem = (grid[indexY + 1][indexX] < WALL &&
                          ids.find(WALL - grid[indexY + 1][indexX]) != ids.end());
                  if(bInConItem || (grid[indexY + 1][indexX] == EMPTY && l(indexX,indexY + 1)))
                  {
          //           cout << "grid[yi + 1][xi]=" << grid[yi + 1][xi]<<endl;
                     //now check the items around
                     grid[indexY + 1][indexX] = static_cast<int>(step_num);
                     bContinue = true;
                  }
               }
            }
         }         
      }

      if(bFound)
         break;

      if(!bContinue)
      {
         if(bReturnPartial)
            break;
         else
            return result;
      }

      if(x_l > 0)
         --x_l;
      if(y_l > 0)
         --y_l;
      if(x_h < sizeX - 1)
         ++x_h;
      if(y_h < sizeY - 1)
         ++y_h;


      bContinue = false;
      ++step_num;
      cout<<"step="<<step_num<<endl;
//      if(step_num > )
//      {
#ifdef _VIZUALIZE
         auto w = 320;
         auto h = 240;
         AutoDlg dlg(&grid,w,h,ax,ay,bx,by);
         dlg.exec();
#endif
//         break;
//      }
   }
/*
   AutoDlg dlg(&grid,320,240,ax,ay,bx,by);
   dlg.exec();
   auto volatile z = 1;
   if(z == 2)
   {
      AutoDlg dlg1(strategyClass.getLayerNext(),320,240,ax,ay,bx,by);
       dlg1.exec();
   }
*/
   auto construct_path = [&step_num,&grid,&result,sizeX,sizeY](int xx,int yy)
   {
      cout<<"construct_path start"<<endl;
      result.assign(step_num,-1);
      result[step_num - 1] = UniCoord(static_cast<char16_t>(xx),static_cast<char16_t>(yy));
      --step_num;
      for(; step_num > 0; --step_num)
      {
         UniCoord cur_point = result[step_num];
//         cout<<"grid x - 1="<<grid[cur_point.coord.y][cur_point.coord.x - 1]<<endl;
//         cout<<"grid x + 1="<<grid[cur_point.coord.y][cur_point.coord.x + 1]<<endl;
//         cout<<"grid y - 1="<<grid[cur_point.coord.y - 1][cur_point.coord.x]<<endl;
//         cout<<"grid y + 1="<<grid[cur_point.coord.y + 1][cur_point.coord.x]<<endl;
         auto pt_x = cur_point.coord.x;
         auto pt_y = cur_point.coord.y;
//         cout<<"pt_x="<<pt_x<<"pt_y="<<pt_y<<endl;
         if(cur_point.pos >= 0)
         {
            if(pt_x - 1 > 0 && grid[pt_y][pt_x - 1] == static_cast<int>(step_num))
            {
               result[step_num - 1] = UniCoord(cur_point.coord.x - 1,cur_point.coord.y);
               continue;
            }
            else if(pt_x + 1 < sizeX && grid[pt_y][pt_x + 1] == static_cast<int>(step_num))
            {
               result[step_num - 1] = UniCoord(cur_point.coord.x + 1,cur_point.coord.y);
               continue;
            }
            else if(pt_y - 1 > 0 && grid[pt_y - 1][pt_x] == static_cast<int>(step_num))
            {
               result[step_num - 1] = UniCoord(cur_point.coord.x,cur_point.coord.y - 1);
               continue;
            }
            else if(pt_y + 1 < sizeY && grid[pt_y + 1][pt_x] == static_cast<int>(step_num))
            {
               result[step_num - 1] = UniCoord(cur_point.coord.x,cur_point.coord.y + 1);
               continue;
            }
         }
      }
      cout<<"construct_path end"<<endl;
   };
   if(bFound)
   {
      construct_path(static_cast<int>(bx),static_cast<int>(by));
      bReturnPartial = false; //the path is completed
   }
   else if(bReturnPartial)
   {
      int bxTmp = bx;
      int byTmp = by;
      auto step_num_partial = strategyClass.calculateStepNum2(ax,ay,
                                                              bxTmp,
                                                              byTmp,x_l,x_h,y_l,y_h);
      bx = bxTmp;
      by = byTmp;
      cout<<"step_num_partial="<<step_num_partial<<endl;
/*
      //try to construct the part of the shortest path
      auto min_l = std::hypot(abs(static_cast<int>(bx-ax)),abs(static_cast<int>(by-ay)));
      auto min_x = ax;
      auto min_y = ay;
      //it may happen in some cases that the shortest path
      //consists of one cell. i.e. there is no path
      //because other connectors occupy nearest cells
      //for this case we use step_num_partial
      auto step_num_partial = 0;
      for(auto indexX = x_l; indexX <= x_h; ++indexX)
      {
         for(auto indexY = y_l; indexY <= y_h; ++indexY)
         {
            if(grid[indexY][indexX] > 0)
            {
               cout<<"grid[indexY][indexX]="<<grid[indexY][indexX]<<endl;
               auto temp = std::hypot(abs(static_cast<int>(bx - indexX)),abs(static_cast<int>(by - indexY)));
               if(temp < min_l)
               {
                  min_l = temp;
                  min_x = indexX;
                  min_y = indexY;
                  step_num_partial = grid[indexY][indexX];
               }
            }
         }
      }
*/
      if(step_num_partial == 0)
      {
         //no path just add ax,bx and multipate will be later created
         //for this coordinates
         result.push_back(UniCoord(ax,ay));
      }
      else
      {
         step_num = step_num_partial;
         construct_path(static_cast<int>(bx),static_cast<int>(by));
      }
      bReturnPartial = true;//the path is not completed;
   }
   cout<<"lee end"<<endl;
   return result;
}
//deprecated
bool PcbAutoConstructor::lee(vector<vector<int> >& grid,
         int W,int H, //grid dimemsions
         VecIndex ax, VecIndex ay, VecIndex bx, VecIndex by, //start and end coordinates
         int& len, //resulting length of found way
         vector<UniCoord>& v0, //arrays for storing coordinates for analyzing
         vector<UniCoord>& v1, //one for current and the other for next interation
         set<ITEM_ID> ids //ids of connectors we need to find way from...to
                )
{
   grid[ay][ax] = 0;
   char16_t k = 1; //initial step number
   //initial coordinate = starting point
   v1[0] = UniCoord(static_cast<char16_t>(ax),
                   static_cast<char16_t>(ay));
   v1[1] = -1; //break marker after the last coordinate
   bool bFound = false; //successful result marker
   VecIndex j = 0;
   len = 0;
   do
   {
      vector<UniCoord> *v_cur = k&1 ? &v1:&v0; //current array with coordinates to be analyzed
      vector<UniCoord> *v_next = k&1 ? &v0:&v1; //here we store next coordinates to analyze
      j = 0; //counter for array of next coordinates.
      int counter = 0;
      for(VecIndex i = 0; v_cur->at(i).pos != -1;++i, ++counter)
      {
         //take coordinate and analyze cells around them
         //add cells to the list of cells to be analyzed in case
         // they match criteria
         char16_t xx = v_cur->at(i).coord.x;
         char16_t yy = v_cur->at(i).coord.y;
         if((xx - 1) >= 0)
         {
            if((bFound = checkCell(grid,v_next,k,j,xx - 1,yy,bx,by,ids)))
               break;
         }
         if((xx + 1) < W)
         {
            if((bFound = checkCell(grid,v_next,k,j,xx + 1,yy,bx,by,ids)))
               break;
         }
         if((yy - 1) >= 0)
         {
            if((bFound = checkCell(grid,v_next,k,j,xx,yy - 1,bx,by,ids)))
               break;
         }
         if((yy + 1) < H)
         {
            if((bFound = checkCell(grid,v_next,k,j,xx,yy + 1,bx,by,ids)))
               break;
         }
      }
//      cout<<"counter"<<counter<<endl;
//      cout<<"k="<<k<<" j="<<j<<" found="<<bFound<<" looping="<<looping<<endl;
      if(bFound)
         break;
      v_next->at(j) = -1;
      ++k;
   }while(j);
   //restore the shortest path
   if(bFound)
   {
      //restore the calculated way
      auto& vx = v0;
      auto& vy = v1;
      len = k;
      vx[k] = UniCoord(static_cast<int>(bx));
      vy[k] = UniCoord(static_cast<int>(by));
      --k;
      while(true)
      {
         auto xx = static_cast<VecIndex>(vx[k + 1].pos);
         auto yy = static_cast<VecIndex>(vy[k + 1].pos);
         if(vy[k + 1].pos - 1 >= 0 &&
            grid[yy - 1][xx] == k)
         {
            vx[k] = vx[k + 1].pos;
            vy[k] = vy[k + 1].pos - 1;
         }
         else if(vy[k + 1].pos + 1 < H &&
                 grid[yy + 1][xx] == k)
         {
            vx[k] = vx[k + 1].pos;
            vy[k] = vy[k + 1].pos + 1;
         }
         else if(vx[k + 1].pos - 1 >= 0 &&
                 grid[yy][xx - 1] == k)
         {
            vx[k] = vx[k + 1].pos - 1;
            vy[k] = vy[k + 1].pos;
         }
         else if(vx[k + 1].pos + 1 < W &&
                grid[yy][xx + 1] == k)
         {
            vx[k] = vx[k + 1].pos + 1;
            vy[k] = vy[k + 1].pos;
         }
         else
         {
            len = 0;
            return false;
         }
         if(k == 0)
            break;
         --k;
      }
      return true;
   }
   else
      return false;
}

int PcbAutoConstructor::selectBestFromPartial(vector<vector<UniCoord> >& res,int x,int y)
{
   auto min_l = 99999;
   size_t min_index;
   for(size_t i = 0; i < res.size(); ++i)
   {
      auto l = std::hypot(x - res[i].at(res[i].size() - 1).coord.x,y - res[i].at(res[i].size() - 1).coord.y);
      if (l < min_l)
      {
         min_l = static_cast<int>(l);
         min_index = i;
      }
   }
   return static_cast<int>(min_index);
}

ConstructedLayer PcbAutoConstructor:: constructOneLayer(BoardLayer& boardLayer,
                                                       vector<SmartPtr<GraphicalItem>>& vcCons,
                                                       ConstructedLayer& createdItems,
                                                       PcbLayoutVec& m,
                                                       LeeConstrPathStrategy& strategyClass, //strategy for selecting next point on another layer
                                                       bool bProducePartial)
{
    auto sizeY = m.size();
    auto sizeX = m.at(0).size();
    auto clearL = [&m,sizeX,sizeY](){
       for(VecIdsInc ln = 0; ln < sizeY; ++ln)
          for(VecIdsInc cl = 0; cl < sizeX; ++cl)
             m[ln][cl] = ID_NONE;
    };

    AUTO_SORT index = TOP_LEFT;
    //VCconID->physical connectors
    ConstructedLayer vcIdToConPoints; //result to be returned
    //results for each sorting - to find the best one afrer
    map<AUTO_SORT,ConstructedLayer> mapOfConnectors;
    map<int,int> partialMap;
    while(true)
    {

       set<QString> toDeleteSet;


       std::sort(vcCons.begin(),vcCons.end(),
                 [&index](SmartPtr<GraphicalItem> rp,SmartPtr<GraphicalItem> lp)
       {
          ConnectorGraphicalItem* connector1 = static_cast<ConnectorGraphicalItem*>(rp.get());
          ConnectorGraphicalItem* connector2 = static_cast<ConnectorGraphicalItem*>(lp.get());
          PointF start1 = connector1->getPoints()->at(0);
          PointF end1 = connector1->getPoints()->at(connector1->getPoints()->size() - 1);
          PointF start2 = connector2->getPoints()->at(0);
          PointF end2 = connector2->getPoints()->at(connector2->getPoints()->size() - 1);
          PointF rpt((start1.x() + end1.x())/2,(start1.y() + end1.y())/2);
          PointF lpt((start2.x() + end2.x())/2,(start2.y() + end2.y())/2);
          //return start1.y() < start2.y() && end1.y() < end2.y();
          if(index == TOP_LEFT)
             return rpt.y() < lpt.y() && rpt.x() < lpt.x();
          else if(index == TOP_RIGHT)
             return rpt.y() < lpt.y() && rpt.x() > lpt.x();
          else if(index == BOTTOM_LEFT)
             return rpt.y() > lpt.y() && rpt.x() < lpt.x();
          else
             return rpt.y() > lpt.y() && rpt.x() > lpt.x();
       });

       auto connectors = boardLayer.getConnectItemsInLevel();
       auto non_connector_items = boardLayer.getItemsInLevel();
       auto partialNum = 0;
       for(VecIndex i = 0; i < vcCons.size();++i)
       {
           if(!continueProcess)
               throw OperationAborted;
           //clear board before start
           //clearL();
           clearBoard(m,true);
           ConnectorGraphicalItem* connector = static_cast<ConnectorGraphicalItem*>(vcCons[i].get());
           cout<<"ID of connector:"<<connector->getID()<<" name="<<connector->getName()<<endl;
           //now we get items that this connector connects to
           set<ITEM_ID> ids;
           auto pMap = connector->getConnectedItems();
           for(auto& item:*pMap)
              ids.insert(item.second->getID());


           fillPcb(m,non_connector_items,ids,0,0,boardLayer.getLevel());
           fillPcb(m,connectors,ids,0,0,boardLayer.getLevel());
           fillPcb(m,&vcIdToConPoints,ids,0,0,boardLayer.getLevel());
           if(createdItems.size() > 0)
              fillPcb(m,&createdItems,ids,0,0,boardLayer.getLevel());


           PointF startPoint = connector->getFirstPoint();
           PointF endPoint = connector->getLastPoint();
           int ax = static_cast<int>(startPoint.x()/fConWidth);
           int ay = static_cast<int>(startPoint.y()/fConWidth);
           int bx = static_cast<int>(endPoint.x()/fConWidth);
           int by = static_cast<int>(endPoint.y()/fConWidth);
           cout<<"x:"<<startPoint.x()<<"y:"<<startPoint.y()<<"x1:"<<endPoint.x()<<"y1:"<<endPoint.y();
           //Need to be investigated more closely.For now disable this case
           if(ax == bx && ay == by)
               continue;


           //******** lee based on vectors call. commented
                         //if(PcbAutoConstructor::lee(m,static_cast<int>(sizeX),
                         //       static_cast<int>(sizeY),
                         //       static_cast<VecLayerInrementer>(ax),
                         //       static_cast<VecLayerInrementer>(ay),
                         //       static_cast<VecLayerInrementer>(bx),
                         //       static_cast<VecLayerInrementer>(by),len,px,py,ids))
           //********
           auto bReturnPartial = bProducePartial;
           auto result = PcbAutoConstructor::lee(m,
                                                 static_cast<VecLayerInrementer>(ax),
                                                 static_cast<VecLayerInrementer>(ay),
                                                 static_cast<VecLayerInrementer>(bx),
                                                 static_cast<VecLayerInrementer>(by),ids,
                                                 strategyClass,
                                                 bReturnPartial);
           if(result.size() > 0)
           {
              vector<PointF> points; 
              createPointsForLineFromLeePath(points,result);
              //correct start and possibly end points for accuracy
              //****************************
              points[0].setX(connector->getFirstPoint().x());
              points[0].setY(connector->getFirstPoint().y());
              if(!bReturnPartial)
              {
                 points[points.size() - 1].setX(connector->getLastPoint().x());
                 points[points.size() - 1].setY(connector->getLastPoint().y());
              }
              //*****************************
              auto p = SmartPtr<GraphicalItem>::make_smartptr<ConnectorGraphicalItem>(points,
                                                fConWidth,
                                                boardLayer.getLevel(),
                                                CONNECTOR_TYPE::BOARD,
                                                IDsGenerator::instance()->getNewID());
              QString str_id = QString::number(connector->getID());
              vcIdToConPoints.insert(multimap<QString,SmartPtr<GraphicalItem>>::value_type(str_id,p));
//              cout<<"Inserted for connector ID="<<str_id.toStdString()<<" address="<<p.get()<<endl;
              if(bReturnPartial) //partial part was returned
              {
                 //we have first part of partial path from ax,ay
                 // points[points.size() - 1)
                 //Now we need to get second part from bx,by to points[points.size() - 1)
                 partialNum++;
                 vector<PointF> points1;
                 clearL();
                 fillPcb(m,non_connector_items,ids,0,0);
                 fillPcb(m,connectors,ids,0,0);
                 fillPcb(m,&vcIdToConPoints,ids,0,0);
                 if(createdItems.size() > 0)
                    fillPcb(m,&createdItems,ids,0,0,boardLayer.getLevel());

                 strategyClass.setStrategy(LEE_STRATEGY::SHORTEST_PATH);
                 auto result1 = PcbAutoConstructor::lee(m,
                                                        static_cast<VecLayerInrementer>(bx),
                                                        static_cast<VecLayerInrementer>(by),
                                                        static_cast<VecLayerInrementer>(result[result.size() - 1].coord.x),
                                                        static_cast<VecLayerInrementer>(result[result.size() - 1].coord.y),
                                                        ids,
                                                        strategyClass,
                                                        bReturnPartial);
                 createPointsForLineFromLeePath(points1,result1);
                 //correct start point for accuracy
                 //*****************************
                 points[0].setX(connector->getLastPoint().x());
                 points[0].setY(connector->getLastPoint().y());
                 //*****************************

                 auto p1 = SmartPtr<GraphicalItem>::make_smartptr<ConnectorGraphicalItem>(points1,
                                                   fConWidth,
                                                   boardLayer.getLevel(),
                                                   CONNECTOR_TYPE::BOARD,
                                                   IDsGenerator::instance()->getNewID());
                 vcIdToConPoints.insert(multimap<QString,SmartPtr<GraphicalItem>>::value_type(str_id,p1));

              }
           }
#ifdef _VIZUALIZE
           auto w = 320;
           auto h = 240;
           AutoDlg dlg(&m,w,h,ax,ay,bx,by);
           dlg.exec();
#endif
           ++progrCounter;
       }
       //store number of partial connectores for each sorting
       partialMap[index] = partialNum;
       if(partialNum == 0)
       {
          //we are done.
          return vcIdToConPoints;
       }
       else
       {
          //store results
          mapOfConnectors[index] = std::move(vcIdToConPoints);
          cout<<"index="<<index<<" num="<<vcIdToConPoints.size()<<endl;
          //in case the map was copied(not moved) clear it
          vcIdToConPoints.clear();

          //try differents sorting
          index = getNextAutoSort(index);
          if(index == SORT_NONE)
          {
             //we've tried all sortings
             //let's try to find the best processing
             //i. e. the one with minimum partial connectors
             AUTO_SORT sortMax = index;
             size_t min = 256  * 256;
             for(auto oneProcessing:partialMap)
             {
                if(oneProcessing.second < static_cast<int>(min))
                {
                   min = oneProcessing.second;
                   sortMax = static_cast<AUTO_SORT>(oneProcessing.first);
                }
             }
             if(sortMax != SORT_NONE)
                return mapOfConnectors.find(sortMax)->second;
             else
                return mapOfConnectors.begin()->second;
             break;
          }
       }
    }
}

SmartPtr<GraphicalItem> PcbAutoConstructor::createMultiplateForConnector(SmartPtr<GraphicalItem>& con,
                                                                         BOARD_LEVEL_ID baseLayer)
{
   auto level1 = con->getLevel();
   if(level1 == baseLayer) //in case the layers are equal we do not create anything
      return SmartPtr<GraphicalItem>();
   vector<BOARD_LEVEL_ID> levels = {level1,baseLayer};
   return ItemsFactory::createRoundMultiPlate(con->abs_x(),con->abs_y(),
                                                                  MULPLATE_D_EX,MULPLATE_D_IN,
                                                                  levels,ID_NONE,1,1);
}


int PcbAutoConstructor::constructPcbLayoutInternal(BoardLayersWrapper& boardLayers,
                                            ConMap& simleVcCons,                         //input
                                            ConMap& dualVcCons,                          //input
                                            const int w,const int h,                     //input
                                            ConstructedLayer& result,//output
                                            map<ITEM_ID,vector<SmartPtr<GraphicalItem>>>& mapOfMultiplates,//output
                                            set<ITEM_ID>& idOfSuccVcCons //output
                                                   )


{

  VecLayerInrementer sizeX = static_cast<VecLayerInrementer>(w/fConWidth);
  VecLayerInrementer sizeY = static_cast<VecLayerInrementer>(h/fConWidth);
  PcbLayoutVec m(sizeY,vector<ITEM_ID>(sizeX,ID_NONE));
  vector<UniCoord> px((sizeX + sizeY) * 2,ID_NONE);
  vector<UniCoord> py((sizeX + sizeY) * 2,ID_NONE);
  map<QString,vector<PointF> > mapOfLinesData;
  int ret = 0; //0 - means success
  LeeConstrPathStrategy leeStrategy(LEE_STRATEGY::LOWEST_COPPER_DENSITY);
  map<BOARD_LEVEL_ID, vector<vector<float> > > layersDensity;
  vector<SmartPtr<GraphicalItem>> vcConsCopy;
  try
  {
    for(auto& layer:simleVcCons)
    {
       for(auto& item:layer.second)
       {
          auto copyCon = item->clone();
          copyCon->setID(item->getID());
          vcConsCopy.push_back(copyCon);
       }
    }
    for(auto& layer:dualVcCons)
    {
       for(auto& item:layer.second)
       {
          auto copyCon = item->clone();
          copyCon->setID(item->getID());
          vcConsCopy.push_back(copyCon);
       }
    }

    for(int i = 0 ; i < 2 ; ++i)
    {
       auto iterationCounter = iIterNum;
       leeStrategy.setStrategy(LEE_STRATEGY::SHORTEST_PATH);
       auto& allVCons = (i == 0 ? simleVcCons : dualVcCons);
       BOARD_LEVEL_ID prevLayerId = BOARD_LEVEL_ID::LEVEL_NONE;
       auto multiplateL = [fConWidth = fConWidth] ( PointF pt,vector<BOARD_LEVEL_ID>&& levels)
       {
          return ItemsFactory::createRoundMultiPlate(pt.x()
                                                   ,pt.y(),
                                                   fConWidth * 1.5,fConWidth/1.5,
                                                   std::move(levels),ID_NONE,1,1);
       };
       auto mpPushL = [&mapOfMultiplates](SmartPtr<GraphicalItem>& mp,
            ConnectorGraphicalItem *pC,int id,int index)
       {
          if(mp.get() != nullptr)//check for empty object
          {
             pushIntoMappedVector(mapOfMultiplates,id,mp);
//           auto c = static_cast<ConnectorGraphicalItem*>(vcCon.get());
             pC->insertConnectedNode(index,mp);
          }
       };

       for(auto oneLayer = allVCons.begin(); oneLayer != allVCons.end();)
       {
          {
             std::lock_guard<std::mutex> mGuard(dataM);
             sprintf(autoStr,"Part:%d,iteration:%d,prepating data for layer:%d",
                     i,iIterNum - iterationCounter + 1,oneLayer->first);
             bDataReady = true;
          }

          auto prevLayerVCons = allVCons.find(prevLayerId);
          if(prevLayerId != BOARD_LEVEL_ID::LEVEL_NONE &&
                  prevLayerVCons != allVCons.end() &&
                  prevLayerVCons->second.size() > 0)
          {
             //add items from previous layer with multiplatesmp,
             //and try to construct this layer using them
             for(auto& vcCon:allVCons.find(prevLayerId)->second)
             {
                vector<SmartPtr<GraphicalItem>> multiplates;
                auto id_m = vcCon->getID();
                auto mp = multiplateL(static_cast<ConnectorGraphicalItem*>(vcCon.get())->getLastPoint(),
                                           std::vector<BOARD_LEVEL_ID>{prevLayerId,oneLayer->first});

                auto c = static_cast<ConnectorGraphicalItem*>(vcCon.get());
                mpPushL(mp,c,id_m,c->pointsNum() - 1);

                auto mp1 = multiplateL(static_cast<ConnectorGraphicalItem*>(vcCon.get())->getFirstPoint(),
                                           std::vector<BOARD_LEVEL_ID>{prevLayerId,oneLayer->first});

                mpPushL(mp1,c,id_m,0);
                oneLayer->second.push_back(vcCon);
             }
          }
          //after we copied items from previous layer erase remove them
          //from previous layer
          if(allVCons.find(prevLayerId) != allVCons.end())
             allVCons.find(prevLayerId)->second.clear();
          auto boardLayer = boardLayers.getLayer(oneLayer->first);
          //call to cunstruct one layer,partial connectors
          //should be returned in case there are more
          //than one layer
          {
             std::lock_guard<std::mutex> mGuard(dataM);
             sprintf(autoStr,"Part:%d,iteration:%d,constructing layer:%d",
                     i,iIterNum - iterationCounter + 1,oneLayer->first);
             bDataReady = true;
          }
          //set layer density for the next layer
          if(std::next(oneLayer) != allVCons.end())
          {
             auto nextLayerDens = layersDensity.find(std::next(oneLayer)->first);
             if(nextLayerDens != layersDensity.end())
                leeStrategy.setDensity(&nextLayerDens->second);
          }
          auto res = constructOneLayer(*boardLayer,oneLayer->second,result,m,leeStrategy,
                                       allVCons.size() > 1 && (std::next(oneLayer) != allVCons.end()
                                    || iterationCounter > 0));
          {
             std::lock_guard<std::mutex> mGuard(dataM);
             sprintf(autoStr,"Part:%d,iteration:%d,finishing constructing layer:%d",
                     i,iIterNum - iterationCounter + 1,oneLayer->first);
             bDataReady = true;
          }
          //calculate and save layer density
          layersDensity[oneLayer->first] = calculateCopperDensity(
                                            LeeConstrPathStrategy::cellNumber,m);
          if(allVCons.size() == 1)
          {
             //we have PCB with one layer.
             result.insert(res.begin(),res.end());
             vector<SmartPtr<GraphicalItem>> temp;
             //find unsuccessfule VCs and copy them
             for(auto& item:oneLayer->second)
             {
                if(res.find(QString::number(item->getID())) == res.end())
                {
                   temp.push_back(item);
                }
             }
             //remove those schematic connectors from input vector
             //for whome there are consructed physical connectors
             oneLayer->second.clear();
             oneLayer->second.assign(temp.begin(),temp.end());
             //Increment to finish for(...) cycle.
             ++oneLayer;
          }
          else
          {
             //remove schematic connectors from input vector in case there were
             //consructed new pcb connectors for them
             vector<SmartPtr<GraphicalItem>> temp;
             for(auto iter = oneLayer->second.begin(); iter != oneLayer->second.end(); ++iter)
             {
                QString key = QString::number((*iter)->getID());
                auto num = res.count(key);
                //do not remove vcCons with partial connectors and without
                //constructed connectors num == 0(without) num > 1 (partial)
                if(num == 0 || num > 1)
                   temp.push_back(*iter);
                if(num > 1)
                {
                   //two partial connectors
                   auto partialRange = res.equal_range(key);
                   vector<SmartPtr<GraphicalItem>> partialCons;
                   for(auto it = partialRange.first; it != partialRange.second; ++it)
                      partialCons.push_back(it->second);
                   //update connector first and last points in accordance with partial connectors points
                   ConnectorGraphicalItem *con1 = static_cast<ConnectorGraphicalItem*>(partialCons.at(0).get());
                   ConnectorGraphicalItem *con2 = static_cast<ConnectorGraphicalItem*>(partialCons.at(1).get());
                   ConnectorGraphicalItem *schemCon = static_cast<ConnectorGraphicalItem*>(iter->get());
                   schemCon->setFirstPoint(con1->getLastPoint());
                   schemCon->setLastPoint(con2->getLastPoint());
                }
                if(num == 1)
                {
                   //check if need to add multiplate for vc connectors that
                   //connects items from different layers
                   auto resCon = res.find(key);
                   auto conLayer = resCon->second->getLevel();
                   //for this VC connector we have created physical coonector
                   auto pVCon = static_cast<ConnectorGraphicalItem*>(iter->get());
                   auto pMapConItems = pVCon->getConnectedItems();
                   //Compare layers of connected items with the Layer of physical connector
                   //create multiplate in caae they differ.
                   //auto layer0 = BOARD_LEVEL_ID::LEVEL_NONE;
                   //auto layer1 = BOARD_LEVEL_ID::LEVEL_NONE;
                   auto cnt = 0;
                   for(auto itConItems = pMapConItems->begin(); itConItems != pMapConItems->end() && cnt < 2 ; ++itConItems, ++cnt)
                   {
                      //check for multiplate.in this case we do not have
                      //to create another multiplate
                      MultiplateGraphicalItem *pMp = nullptr;
                      if((pMp = dynamic_cast<MultiplateGraphicalItem*>(itConItems->second.get())) == nullptr
                              || !pMp->isLayerIn(itConItems->second->getLevel()))
                      {
                         if(itConItems == pMapConItems->begin())
                         {
                            auto mp1 = multiplateL(pVCon->getFirstPoint(),
                                 std::vector<BOARD_LEVEL_ID>{itConItems->second->getLevel(),conLayer});
                            mpPushL(mp1,pVCon,(*iter)->getID(),0);
                         }
                         else
                         {
                            auto mp1 = multiplateL(pVCon->getLastPoint(),
                                 std::vector<BOARD_LEVEL_ID>{itConItems->second->getLevel(),conLayer});
                            mpPushL(mp1,pVCon,(*iter)->getID(),pVCon->pointsNum() - 1);
                         }
                      }
/*
                      auto bMultiPlate = dynamic_cast<MultiplateGraphicalItem*>(iter->second.get()) != 0;
                      if(cnt == 0)
                         layer0 = bMultiPlate ? LEVEL_ALL : iter->second->getLevel();
                      else
                         layer1 = bMultiPlate ? LEVEL_ALL : iter->second->getLevel();

                      if(cnt == 0)
                         layer0 = iter->second->getLevel();
                      else
                         layer1 = iter->second->getLevel();
*/
                   }
/*
                   if(layer0 != LEVEL_ALL && layer0 != conLayer)
                   {
                      auto mp1 = multiplateL(pVCon->getFirstPoint(),
                                                   std::vector<BOARD_LEVEL_ID>{layer0,conLayer});
                      mpPushL(mp1,pVCon,(*iter)->getID(),0);

                   }
                   if(layer1 != LEVEL_ALL && layer1 != conLayer)
                   {
                      auto mp1 = multiplateL(pVCon->getLastPoint(),
                                                   std::vector<BOARD_LEVEL_ID>{layer1,conLayer});
                      mpPushL(mp1,pVCon,(*iter)->getID(),pVCon->pointsNum() - 1);

                   }
*/
                   idOfSuccVcCons.insert((*iter)->getID());
                }
             }
             //update schenatic connectors list
             oneLayer->second.clear();
             oneLayer->second.assign(temp.begin(),temp.end());
             //add constructed connectors into list for all layers
             result.insert(res.begin(),res.end());
             //delete multiplates we were not able to construct connector for
//           for(auto& item:oneLayer->second)
//           {
//             mapOfMultiplates.erase(item->getID());
//           }
             cout<<"Iteration:"<<iterationCounter<<endl;
             prevLayerId = oneLayer->first;
             if(std::next(oneLayer) == allVCons.end() && oneLayer->second.size() > 0)
             {
                if(iterationCounter-- > 0)
                {
                   --oneLayer;
                   leeStrategy.setStrategy(LEE_STRATEGY::LOWEST_COPPER_DENSITY);
                   continue;
                }
             }
             ++oneLayer;
          }
       }
    }
    //restore geometry of those items that were not constructed
    auto pConnectors = boardLayers.getLayer(BOARD_LEVEL_ID::LEVEL_VC)->getConnectItemsInLevel();
    for(auto& item:vcConsCopy)
    {
       auto id = QString::number(item->getID());
       if(pConnectors->find(id) != pConnectors->end())
       {
          boardLayers.getLayer(BOARD_LEVEL_ID::LEVEL_VC)->deleteGraphicalItemFromLevel(id);
          boardLayers.getLayer(BOARD_LEVEL_ID::LEVEL_VC)->addGraphicalItemToLevel(item);
//          (*pConnectors)[id] = item;`
       }
    }
  }
  catch (int e)
  {
     // 20 means aborted operation
     ret = e;
  }
  return ret;
}


int PcbAutoConstructor:: constructPcbLayoutInternal2(BoardLayersWrapper& boardLayers,
                                                    vector<SmartPtr<GraphicalItem>>& simpleVcCons,//input
                                                    const int w,const int h,                     //input
                                                    ConstructedLayer& result,//input/output
                                                    map<ITEM_ID,vector<SmartPtr<GraphicalItem>>>& mapOfMultiplates,//output
                                                    set<ITEM_ID>& idOfSuccVcCons //output
                                                           )
{
   VecLayerInrementer sizeX = static_cast<VecLayerInrementer>(w/fConWidth);
   VecLayerInrementer sizeY = static_cast<VecLayerInrementer>(h/fConWidth);
   map<BOARD_LEVEL_ID,PcbLayoutVec> mLayerToLayout;
   //fill layouts with existing items
   for(auto& layer:layers)
   {
      mLayerToLayout[layer] = PcbLayoutVec(sizeY,vector<ITEM_ID>(sizeX,ID_NONE));
      clearBoard(mLayerToLayout.at(layer),true);
      set<ITEM_ID> ids;
      fillPcb(mLayerToLayout.at(layer),
              boardLayers.getLayer(layer)->getConnectItemsInLevel(),
              ids,0,0,layer);
      fillPcb(mLayerToLayout.at(layer),
              boardLayers.getLayer(layer)->getItemsInLevel(),
              ids,0,0,layer);

      fillPcb(mLayerToLayout.at(layer),
                    &result,
                    ids,0,0,layer);
   }
   vector<UniCoord> px((sizeX + sizeY) * 2,ID_NONE);
   vector<UniCoord> py((sizeX + sizeY) * 2,ID_NONE);
   map<QString,vector<PointF> > mapOfLinesData;
   int ret = 0; //0 - means success
   LeeConstrPathStrategy leeStrategy(LEE_STRATEGY::LOWEST_COPPER_DENSITY);
   map<BOARD_LEVEL_ID, vector<vector<float> > > layersDensity;
   vector<SmartPtr<GraphicalItem>> vcConsCopy;
   leeStrategy.setLayout(&mLayerToLayout); 
   vector<vector<UniCoord>> resConnector;
   ConstructedLayer createdItems;
//   auto iterationMax = 4;
   try
   {
       auto createMP = [fConWidth = fConWidth](PointF& pt,vector<BOARD_LEVEL_ID>&& layers)
                       {
                          return ItemsFactory::createRoundMultiPlate(pt.x(),pt.y(),fConWidth * 2,0.2f,std::move(layers),
                                                                     ID_NONE,1,1);
                       };
      auto counter = 0;
      for(auto& vcCon:simpleVcCons)
      {
//         if(counter > 0)
//            break;
         leeStrategy.setStrategy(LEE_STRATEGY::SHORTEST_PATH);
         ConnectorGraphicalItem* connector = static_cast<ConnectorGraphicalItem*>(vcCon.get());
//         cout<<"ID of connector:"<<connector->getID()<<" name="<<connector->getName()<<endl;
         //to begin with current layer of first connected item
         auto layerCurrentIter = std::find(layers.begin(),layers.end(),connector->getConnectedItems()->begin()->second->getLevel());
         //now we get items that this connector connects to
         auto pMap = connector->getConnectedItems();
         set<ITEM_ID> ids;

         for(auto& item:*pMap)
         {
            ids.insert(item.second->getID());
//            cout<<"Inserted ID="<<item.second->getID()<<" layer="<<item.second->getLevel()<<endl;
            if(item.second->getParent() != nullptr)
            {
               auto pMp = static_cast<MultiplateGraphicalItem*>(item.second->getParent());
               if(pMp != nullptr)
               {
                  ids.insert(pMp->getFirstPlate()->getID());
//                  cout<<"Inserted ID="<<pMp->getFirstPlate()->getID()<<" layer="<<pMp->getFirstPlate()->getLevel()<<endl;
                  ids.insert(pMp->getSecondPlate()->getID());
//                  cout<<"Inserted ID="<<pMp->getSecondPlate()->getID()<<" layer="<<pMp->getSecondPlate()->getLevel()<<endl;
               }
            }
         }

         //clear after the previous vcCon
         for(auto layer:layers)
            clearBoard(mLayerToLayout.at(layer),false);

         //fill with the items created during previous step
         for(auto layer:layers)
            fillPcb(mLayerToLayout.at(layer),
                       &createdItems,
                       ids,0,0,layer);
         //drop them off ???????
         createdItems.clear();
         auto bSwapFirstAndLast = true;
         for(auto k = 0; k < 2 && bSwapFirstAndLast; ++k) //swap start and end point for a second attempt
         {
         Rect rect{-1,-1,-1,-1};
         auto iterationCount = 0;
         while(iterationCount < iIterNum)
         {
            {
               std::lock_guard<std::mutex> mGuard(dataM);
               sprintf(autoStr,"Iteration:%d,constructing connector id:%d name:%s layer:",
                       iIterNum - iterationCount + 1,vcCon->getID(),vcCon->getName(),*layerCurrentIter);
               bDataReady = true;
            }

//            fillPcb(mLayerToLayout.at(layerCurent.first),pMap,ids,0,0,layerCurent.first);
            //set the items from previous step and also the items that connect to them as
            //opaque for the constructed connector
            auto w = 320;
            auto h = 240;
            {
#ifdef _VIZUALIZE
               AutoDlg dlg(&mLayerToLayout.at(*layerCurrentIter),w,h,0,0,0,0);
               dlg.exec();
#endif
            }
//            set<ITEM_ID> idsReplaced;
//            checkCellForConnectedItems(mLayerToLayout.at(*layerCurrentIter),*pMap,boardLayers,idsReplaced);
//            ids.insert(idsReplaced.begin(),idsReplaced.end());
            //prepare start and end points of constructed physical c onnector
            int ax,ay,bx,by;
            if(rect.x1 < 0)
            {
               PointF startPoint = k == 0 ? connector->getFirstPoint() : connector->getLastPoint();
               PointF endPoint = k == 0 ? connector->getLastPoint() : connector->getFirstPoint();
               ax = static_cast<int>(startPoint.x()/fConWidth);
               ay = static_cast<int>(startPoint.y()/fConWidth);
               bx = static_cast<int>(endPoint.x()/fConWidth);
               by = static_cast<int>(endPoint.y()/fConWidth);
               auto ubx = static_cast<size_t>(bx);
               auto uby = static_cast<size_t>(by);
               //this is important.In the situation when > 1 items occupy the same cell
               //set the value of connected item.
               auto val = WALL - pMap->at(static_cast<int>(connector->getPoints()->size()) - 1)->getID();
               auto prevVal = mLayerToLayout.at(*layerCurrentIter)[uby][ubx];
               if(prevVal < WALL)
                  ids.insert(WALL - prevVal);
               mLayerToLayout.at(*layerCurrentIter)[uby][ubx] = val;
            }
            else
            {
               ax = rect.x1;
               ay = rect.y1;
               bx = rect.x2;
               by = rect.y2;
            }
            auto bProducePartial = layers.size() > 1;

            {
#ifdef _VIZUALIZE
               AutoDlg dlg(&mLayerToLayout.at(*layerCurrentIter),w,h,ax,ay,bx,by);
               dlg.exec();
#endif
            }
            leeStrategy.setLayerCurrent(*layerCurrentIter);
            leeStrategy.setIDsConnected(&ids);
            auto layerIDiterTemp = layerCurrentIter;
            ++layerIDiterTemp;
            layerIDiterTemp != layers.end() ? leeStrategy.setLayerNext(*layerIDiterTemp) :
                                              leeStrategy.setLayerNext(*layers.begin());
            auto res = PcbAutoConstructor::lee(mLayerToLayout.at(*layerCurrentIter),
                                                  static_cast<VecLayerInrementer>(ax),
                                                  static_cast<VecLayerInrementer>(ay),
                                                  static_cast<VecLayerInrementer>(bx),
                                                  static_cast<VecLayerInrementer>(by),ids,
                                                  leeStrategy,
                                                  bProducePartial);
            {
#ifdef _VIZUALIZE
               AutoDlg dlg(&mLayerToLayout.at(*layerCurrentIter),w,h,ax,ay,bx,by);
               dlg.exec();
#endif
            }
            resConnector.push_back(std::move(res));

            //restore replaced items' IDS
            map<QString,SmartPtr<GraphicalItem>> itemsToRestore;
/*
            for(auto id:idsReplaced)
            {
               auto sId = QString::number(id);
               SmartPtr<GraphicalItem> ptr;
               boardLayers.getLayer(*layerCurrentIter)->getItem(sId,ptr);
               if(ptr.get() != nullptr)
                  itemsToRestore[std::move(sId)] = ptr;
            }
*/
/*
            for(auto& item:idsReplaced)
            {
               auto tempCoord = UniCoord::fromString(item.first);
               mLayerToLayout.at(*layerCurrentIter)[tempCoord.coord.y][tempCoord.coord.x] = item.second;
            }
*/
            fillPcb(mLayerToLayout.at(*layerCurrentIter),
                    &itemsToRestore,
                    ids,0,0,*layerCurrentIter);
            clearBoard(mLayerToLayout.at(*layerCurrentIter),false);
            if(bProducePartial)
            {
               auto& tmp = resConnector.at(resConnector.size() - 1);
               rect.x1 = tmp.at(tmp.size() - 1).coord.x;
               rect.y1 = tmp.at(tmp.size() - 1).coord.y;
               rect.x2 = bx;
               rect.y2 = by;
            }
            else
            {
               idOfSuccVcCons.insert(vcCon->getID());
               break;
            }
            //
            // move to the next layer and increment iteration counter
            if(layerIDiterTemp == layers.end())
            {
               ++iterationCount;
               layerCurrentIter = layers.begin();
            }
            else
            {
               ++layerCurrentIter;
            }
         }
         //check if the operations for the vcCon are successful and prepare all data for the vcCon
         if(idOfSuccVcCons.find(vcCon->getID()) != idOfSuccVcCons.end())
         {
            bSwapFirstAndLast = false;
            //create connectors and multiplates if needed
            auto currLayer = std::find(layers.begin(),layers.end(),connector->getConnectedItems()->begin()->second->getLevel());
            BOARD_LEVEL_ID prevLayer = BOARD_LEVEL_ID::LEVEL_NONE;
            auto strId = QString::number(vcCon->getID());
            //create connectors and multiplates from the list(s) of points
            for(vector<vector<PointF>>::size_type i = 0 ; i < resConnector.size(); ++i)
            {
               vector<PointF> points;
               createPointsForLineFromLeePath(points,resConnector.at(i));
               if(prevLayer != BOARD_LEVEL_ID::LEVEL_NONE)
               {
                  auto firstPt = PointF(points.at(0).x(),points.at(0).y());
                  createdItems.insert(ConstructedLayer::value_type(strId,createMP(firstPt,{prevLayer,*currLayer})));
               }
               auto newCon = ItemsFactory::createConnector(&points,fConWidth,
                                                        *currLayer,
                                                        CONNECTOR_TYPE::BOARD,
                                                        IDsGenerator::instance()->getNewID(),1,1);
               createdItems.insert(ConstructedLayer::value_type(strId,newCon));
               prevLayer = *currLayer;
               if(++currLayer == layers.end())
                  currLayer = layers.begin();
            }
            result.insert(createdItems.begin(),createdItems.end());
            resConnector.clear();
         }
         }
         ++counter;
         ++progrCounter;
      }
   }
   catch (int e)
   {
      // 20 means aborted operation
      ret = e;
   }
   return ret;
}

void PcbAutoConstructor::constructPcbLayout2(BoardLayersWrapper& boardLayers,                                 //input
                                            vector<SmartPtr<GraphicalItem>>& simpleVcCons,//input
                                            const int w,const int h,                      //input
                                            ConstructedLayer& result,//output
                                            map<ITEM_ID,vector<SmartPtr<GraphicalItem>>>& mapOfMultiplates,//output
                                            set<ITEM_ID>& idOfSuccVcCons //output
                                             )
{
//   constructPcbLayoutInternal2(
//                      boardLayers,simpleVcCons,
//                      w,h,result,mapOfMultiplates,
//                      idOfSuccVcCons);

   auto res = std::async(std::launch::async,&PcbAutoConstructor::constructPcbLayoutInternal2,this,
                    std::ref(boardLayers),std::ref(simpleVcCons),
                    w,h,std::ref(result),
                    std::ref(mapOfMultiplates),
                    std::ref(idOfSuccVcCons));

   progrValue += simpleVcCons.size() * (iIterNum + 1);

   QProgressDialog progress("Processing connectors...",
                            "Abort processing", 0, progrValue,m_parent);

   progress.resize(640,480);
   progress.setWindowModality(Qt::WindowModal);

   while(res.wait_for(std::chrono::milliseconds(500)) != std::future_status::ready)
   {
      progress.setValue(progrCounter);
      progress.repaint();
      {
         std::lock_guard<std::mutex> mGuard(dataM);
         if(bDataReady)
         {
            progress.setLabelText(autoStr);
            bDataReady = false;
         }
         if (progress.wasCanceled())
         {
            continueProcess.store(false);
         }
      }
   }
   if(res.get() == OperationAborted)
   {
      result.clear();
      mapOfMultiplates.clear();
   }

   return;
}



void PcbAutoConstructor::constructPcbLayout(BoardLayersWrapper& boardLayers,                                 //input
                                            ConMap& simleVcCons,                         //input
                                            ConMap& dualVcCons,                          //inpu
                                            const int w,const int h,                     //input
                                            ConstructedLayer& result,//output
                                            map<ITEM_ID,vector<SmartPtr<GraphicalItem>>>& mapOfMultiplates,//output
                                            set<ITEM_ID>& idOfSuccVcCons //output
                                            )
{
//#ifdef _VIZUALIZE
/*
   constructPcbLayoutInternal(
                     boardLayers,simleVcCons,
                     dualVcCons,w,h,result,mapOfMultiplates,
                     idOfSuccVcCons);
*/
   constructPcbLayoutInternal2(
                     boardLayers,simleVcCons.begin()->second,
                     w,h,result,mapOfMultiplates,
                     idOfSuccVcCons);

//   constructPcbLayoutInternal2(
//                     boardLayers,(++simleVcCons.begin())->second,
//                     w,h,result,mapOfMultiplates,
//                     idOfSuccVcCons);

   return;
//#endif
   auto res = std::async(std::launch::async,&PcbAutoConstructor::constructPcbLayoutInternal,this,
                    std::ref(boardLayers),std::ref(simleVcCons),
                    std::ref(dualVcCons),w,h,std::ref(result),
                    std::ref(mapOfMultiplates),
                    std::ref(idOfSuccVcCons));
   for(auto& item:simleVcCons)
   {
      progrValue += item.second.size() * (iIterNum + 1) * 4;
   }
   for(auto& item:dualVcCons)
   {
      progrValue += item.second.size() * (iIterNum + 1) * 4;
   }

   QProgressDialog progress("Processing connectors...",
                            "Abort processing", 0, progrValue,m_parent);

   progress.resize(640,480);
   progress.setWindowModality(Qt::WindowModal);

   while(res.wait_for(std::chrono::milliseconds(500)) != std::future_status::ready)
   {
      progress.setValue(progrCounter);
      progress.repaint();
      {
         std::lock_guard<std::mutex> mGuard(dataM);
         if(bDataReady)
         {
            progress.setLabelText(autoStr);
            bDataReady = false;
         }
         if (progress.wasCanceled())
         {
            continueProcess.store(false);
         }
      }
   }
   if(res.get() == OperationAborted)
   {
      result.clear();
      mapOfMultiplates.clear();
   }
//    std::async(std::launch::async,&PcbAutoConstructor::f,this,std::ref(boardLayers));
}

vector<vector<float> > PcbAutoConstructor::calculateCopperDensity(int cellNumber,PcbLayoutVec& vec)
{
   int sizeY = vec.size();
   int sizeX = vec.at(0).size();
   auto lenY = sizeY/cellNumber;
   if(sizeY % cellNumber)
       ++lenY;
   auto lenX = sizeX/cellNumber;
   if(sizeX % cellNumber)
       ++lenX;
   vector<vector<float> > result(lenY,vector<float>(lenX,0.0f));
   for(auto baseIndexY = 0; baseIndexY < lenY - 1 ; ++baseIndexY)
   {
      for(auto baseIndexX = 0 ; baseIndexX < lenX - 1 ; ++baseIndexX)
      {
         auto sum = 0.0f;
         for(auto indexY = baseIndexY * cellNumber; indexY < (baseIndexY + 1) * cellNumber; ++indexY)
         {
            for(auto indexX = baseIndexX * cellNumber; indexX < (baseIndexX + 1) * cellNumber; ++indexX)
            {
               if(indexX > static_cast<int>(vec.at(0).size()) ||
                  indexY > static_cast<int>(vec.size()) ||
                       vec[indexY][indexX] < EMPTY)
                  ++sum;
            }
         }
         auto value = sum/static_cast<float>(cellNumber*cellNumber);
         if(sum > 0)
            cout<<"result["<<baseIndexY<<"]["<<baseIndexX<<"]"<<endl;
         result[baseIndexY][baseIndexX] = value;
      }
   }
   return result;
}
