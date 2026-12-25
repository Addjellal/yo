function h = uidatepicker(varargin)
%UIDATEPICKER Champ de date, et son calendrier.
%   H = UIDATEPICKER(PARENT) pose un champ de date dans PARENT (une
%   fenêtre UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans
%   parent, UIDATEPICKER crée une fenêtre UIFIGURE.
%   H = UIDATEPICKER(...,Nom,Valeur,...) le règle :
%      'Value'               la date choisie, un datetime ; NaT (par défaut)
%                            si aucune ne l'est. Son heure est oubliée.
%      'Limits'              [PREMIERE DERNIERE], les dates permises
%      'DisplayFormat'       l'écriture de la date, 'dd/MM/yyyy' par exemple
%      'DisabledDates'       des dates qu'on ne peut pas choisir, en ordre
%                            croissant ; NaT(0) les rend toutes
%      'DisabledDaysOfWeek'  des jours de la semaine, de 1 (dimanche) à 7,
%                            ou leurs noms anglais, {'F','Sa'} par exemple
%      'Placeholder'         le texte montré quand Value vaut NaT
%      'Editable'            'off' : le champ ne se tape plus
%
%   ValueChangedFcn est appelé quand l'utilisateur tape une autre date ou
%   la prend dans le calendrier : event.Value et event.PreviousValue.
%
%   Exemple :
%      f = uifigure;
%      d = uidatepicker(f, 'DisplayFormat', 'dd/MM/yyyy');
%      d.Value = datetime(2014, 4, 9);
%      char(d.Value)                   % '09/04/2014'
%      close(f)
%
%   Voir aussi UIFIGURE, UIEDITFIELD, UIDROPDOWN, DATETIME, NAT.
    h = matlibre_uicomposant('uidatepicker', varargin{:});
end
