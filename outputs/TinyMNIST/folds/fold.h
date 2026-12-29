#include "../weights/worker.h"

constexpr int folds=5;
array<int,60000> group;
struct Fold {
    Fit fitted;
    Mat val;
    Labels vy;
    void prepare(const Mat& features,int held){
        Mat x;
        Labels y;
        x.reserve(270000*D);
        auto add=[&](int offset,int count){
            for(int i=0;i<count;i++){
                bool skip=group[i]==held;
                if(skip&&offset!=0)continue;
                auto p=features.begin()+(offset+i)*D;
                auto& dest=skip?val:x;
                dest.insert(dest.end(),p,p+D);
                (skip?vy:y).push_back(labels[i]);
            }
        };
        add(0,60000);add(60000,50000);
        // Repeat only the training originals, preserving the reference order.
        for(int i=0;i<60000;i++)if(group[i]!=held){
            x.insert(x.end(),features.begin()+i*D,features.begin()+(i+1)*D);
            y.push_back(labels[i]);
        }
        add(110000,50000);add(160000,50000);
        require(vy.size()==(held<0?0:12000),"fold size");
        cout<<"fit "<<held<<" "<<y.size()<<" "<<vy.size()<<endl;
        fitted=fit(x,y,true,held<0);
    }
};
