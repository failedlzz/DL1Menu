// LzInternal.ini, saved next to the DLL.
#pragma once
static char iniPath[MAX_PATH];
static void saveSettings(){
    FILE* f=fopen(iniPath,"w"); if(!f)return;
    fprintf(f,"main %d %d %d %d %d %d %d\n",itemId,itemQty,entQty,money,coins,craft,repeatMs);
    fprintf(f,"oldlook %d\n",(int)oldLook);
    fprintf(f,"overlay %d %d %d\n",(int)showMark,(int)showList,listCorner);
    fprintf(f,"float %f %f %f\n",flySpeed,speed.value,jump.value);
    fprintf(f,"name %s\n",entName);
    fprintf(f,"fovdeg %f\n",fovValue);
    fprintf(f,"rate %f\n",fireRate);
    for(int i=0;i<IM_ARRAYSIZE(binds);i++)fprintf(f,"key %d %d\n",i,binds[i].key);
    for(auto& s:spots)fprintf(f,"spot %f %f %f %s\n",s.pos[0],s.pos[1],s.pos[2],s.name);
    for(int i:favItems)fprintf(f,"item %s\n",ITEMS[i].name);
    for(int i:favEnts)fprintf(f,"ent %s\n",ENTITIES[i]);
    fclose(f);
}
static void loadSettings(HMODULE self){
    GetModuleFileNameA(self,iniPath,MAX_PATH);
    char* slash=strrchr(iniPath,'\\'); if(!slash)return;
    snprintf(slash+1,MAX_PATH-(slash+1-iniPath),"LzInternal.ini");
    FILE* f=fopen(iniPath,"r"); if(!f)return;
    char line[320];
    while(fgets(line,sizeof line,f)){
        line[strcspn(line,"\r\n")]=0; int c=0;
        if(sscanf(line,"main %d %d %d %d %d %d %d",&itemId,&itemQty,&entQty,&money,&coins,&craft,&repeatMs)==7){}
        else if(sscanf(line,"oldlook %d",&c)==1)oldLook=c!=0;
        else if(!strncmp(line,"overlay ",8)){ int m,l,k; if(sscanf(line+8,"%d %d %d",&m,&l,&k)==3&&k>=0&&k<IM_ARRAYSIZE(CORNERS)){ showMark=m!=0; showList=l!=0; listCorner=k; } }
        else if(sscanf(line,"float %f %f %f",&flySpeed,&speed.value,&jump.value)==3){}
        else if(sscanf(line,"fovdeg %f",&fovValue)==1){}
        else if(sscanf(line,"rate %f",&fireRate)==1){}
        else if(!strncmp(line,"key ",4)){ int i,k; if(sscanf(line+4,"%d %d",&i,&k)==2&&i>=0&&i<IM_ARRAYSIZE(binds))binds[i].key=k; }
        else if(!strncmp(line,"spot ",5)){ Spot s{}; if(sscanf(line+5,"%f %f %f %31[^\n]",&s.pos[0],&s.pos[1],&s.pos[2],s.name)==4)spots.push_back(s); }
        else if(!strncmp(line,"name ",5))snprintf(entName,sizeof entName,"%.255s",line+5);
        else if(!strncmp(line,"item ",5)){ for(int i=0;i<IM_ARRAYSIZE(ITEMS);i++)if(!strcmp(ITEMS[i].name,line+5)){ favItems.push_back(i); break; } }
        else if(!strncmp(line,"ent ",4)){ for(int i=0;i<IM_ARRAYSIZE(ENTITIES);i++)if(!strcmp(ENTITIES[i],line+4)){ favEnts.push_back(i); break; } }
    }
    fclose(f);
}
