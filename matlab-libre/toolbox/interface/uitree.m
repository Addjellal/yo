function h = uitree(varargin)
%UITREE Arbre, ou arbre à cases à cocher.
%   H = UITREE(PARENT) pose un arbre dans PARENT (une fenêtre UIFIGURE, un
%   UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans parent, UITREE crée une
%   fenêtre UIFIGURE. Ses nœuds se créent par UITREENODE.
%   H = UITREE(PARENT,'checkbox') pose un arbre dont chaque nœud a une case.
%   H = UITREE(...,Nom,Valeur,...) le règle : 'Position', 'Editable' (le
%   texte des nœuds se corrige sur place), 'Multiselect' (choisir plusieurs
%   nœuds, sauf dans un arbre à cases)...
%
%   SelectedNodes rend et règle les nœuds choisis ; CheckedNodes, les nœuds
%   cochés d'un arbre à cases. Cocher un nœud coche tout ce qu'il porte ; un
%   nœud dont tous les enfants sont cochés l'est aussi.
%
%   Les rappels, et ce que porte leur second argument :
%      SelectionChangedFcn     SelectedNodes, PreviousSelectedNodes
%      NodeExpandedFcn         Node, le nœud déplié
%      NodeCollapsedFcn        Node, le nœud replié
%      NodeTextChangedFcn      Node, Text, PreviousText
%      CheckedNodesChangedFcn  CheckedNodes, LeafCheckedNodes,
%                              ParentCheckedNodes, IndeterminateCheckedNodes,
%                              et les mêmes précédés de Previous
%      ClickedFcn, DoubleClickedFcn   InteractionInformation : Node, Level,
%                              Location, ScreenLocation
%
%   Exemple :
%      f = uifigure;
%      t = uitree(f, 'checkbox');
%      fruits = uitreenode(t, 'Text', 'Fruits');
%      pomme = uitreenode(fruits, 'Text', 'Pomme');
%      poire = uitreenode(fruits, 'Text', 'Poire');
%      expand(t)
%      t.CheckedNodes = [pomme poire];
%      numel(t.CheckedNodes)           % 3 : Fruits l'est aussi
%      close(f)
%
%   Voir aussi UITREENODE, EXPAND, COLLAPSE, MOVE, UILISTBOX, UIFIGURE.
    h = matlibre_uicomposant('uitree', varargin{:});
end
