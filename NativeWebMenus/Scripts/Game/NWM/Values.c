class NWM_Reaction
{
 string source, dest, ok, bad;
 int slot = -1;
}

class NWM_Cell
{
 string kind;
 ref array<string> items = {};
 ref map<string,string> fields = new map<string,string>();
 ref NWM_Syntax fn;
 ref NWM_Scope scope;

 // Promise state is pending (0), fulfilled (1), or rejected (2).
 int state, outstanding;
 string outcome, target;
 ref array<ref NWM_Reaction> listeners = {};
}
