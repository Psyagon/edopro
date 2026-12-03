--- a/proc_ritual.lua
+++ b/proc_ritual.lua
@@ -94,6 +94,38 @@
 		return ret1 and repl1,ret2 or repl2
 	end
 end
+function Ritual.MaterialsCanWork(sc,tp,mg,lv,_type,requirementfunc)
+	--using materials can only free up zones, so if using all of them leaves no zone, no group can work
+	--(skipped for rituals summoned from the Extra Deck, since those zones depend on link arrows)
+	if not sc:IsLocation(LOCATION_EXTRA) and Duel.GetMZoneCount(tp,mg,tp)<=0 then return false end
+	local f=requirementfunc or Card.GetRitualLevel
+	if _type==RITPROC_EQUAL then
+		--exact sum: track which totals up to lv the materials can reach
+		if lv>100000 then return true end
+		local reach={[0]=true}
+		for tc in mg:Iter() do
+			local v=f(tc,sc)
+			local v1,v2=v&0xffff,v>>16
+			local new={}
+			for s in pairs(reach) do
+				if v1>0 and s+v1<=lv then new[s+v1]=true end
+				if v2>0 and s+v2<=lv then new[s+v2]=true end
+			end
+			for s in pairs(new) do reach[s]=true end
+			if reach[lv] then return true end
+		end
+		return false
+	else
+		--at least the level: the biggest possible total has to reach it
+		local total=0
+		for tc in mg:Iter() do
+			local v=f(tc,sc)
+			total=total+math.max(v&0xffff,v>>16)
+			if total>=lv then return true end
+		end
+		return false
+	end
+end
 function Ritual.Filter(c,filter,_type,e,tp,m,m2,forcedselection,specificmatfilter,lv,requirementfunc,sumpos)
 	if not (c:IsOriginalType(TYPE_RITUAL) and c:IsOriginalType(TYPE_MONSTER)) or (filter and not filter(c)) or not c:IsCanBeSpecialSummoned(e,SUMMON_TYPE_RITUAL,tp,false,true,sumpos) then return false end
 	local lv=(lv and (type(lv)=="function" and lv(c)) or lv) or c:GetLevel()
@@ -111,6 +143,13 @@
 		mg:Match(specificmatfilter,nil,c,mg,tp)
 	end
 	forcedselection=MergeForcedSelection(c.ritual_custom_check,forcedselection)
+	--SelectUnselectGroup tries every combination before it can return false, which locks up the duel when
+	--there are a lot of possible materials (big hands, Deck/GY materials) and no group works,
+	--so rule out the impossible cases first
+	if not Ritual.MaterialsCanWork(c,tp,mg,lv,_type,requirementfunc) then
+		Ritual.SummoningLevel=nil
+		return false
+	end
 	local res=aux.SelectUnselectGroup(mg,e,tp,1,lv,Ritual.Check(c,lv,WrapTableReturn(forcedselection),_type,requirementfunc),0)
 	Ritual.SummoningLevel=nil
 	return res
