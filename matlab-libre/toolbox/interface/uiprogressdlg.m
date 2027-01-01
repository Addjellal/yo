function d = uiprogressdlg(f, varargin)
%UIPROGRESSDLG Montre où en est un calcul, dans une fenêtre d'application.
%   D = UIPROGRESSDLG(F) pose une barre par-dessus la fenêtre F, créée par
%   UIFIGURE, et rend la main tout de suite. La fenêtre attend derrière
%   jusqu'à CLOSE(D).
%   D = UIPROGRESSDLG(F,Nom,Valeur,...) règle les propriétés de D, qui se
%   changent aussi en cours de route :
%      Value            la part faite, de 0 (par défaut) à 1
%      Message          un texte, ou une cellule de textes : une ligne par case
%      Title            le titre
%      Indeterminate    'on' : la barre va et vient, sans dire où l'on en est
%      ShowPercentage   'on' : la part faite s'écrit aussi en pour cent
%      Cancelable       'on' : un bouton d'annulation
%      CancelText       son texte, 'Cancel' par défaut
%      Icon             '' (par défaut), 'error', 'warning', 'info',
%                       'question', 'success', un fichier d'image ou un
%                       tableau de pixels
%      Interpreter      'none' (par défaut), 'tex', 'latex' ou 'html'
%
%   D.CancelRequested vaut true dès que l'utilisateur a pressé le bouton
%   d'annulation : au programme de le lire et de fermer la boîte. Ce qu'on
%   écrit dans D se voit aussitôt, sans DRAWNOW.
%
%   Sans bureau, le titre et le message du départ s'écrivent dans la console,
%   et personne ne peut annuler.
%
%   Exemple :
%      f = uifigure;
%      d = uiprogressdlg(f, 'Title', 'Somme', 'Cancelable', 'on');
%      total = 0;
%      for k = 1:100
%          if d.CancelRequested, break, end
%          total = total + k;
%          d.Value = k / 100;
%          d.Message = sprintf('Pas %d sur 100', k);
%      end
%      close(d)
%      total                           % 5050
%      close(f)
%
%   Voir aussi UIALERT, UICONFIRM, UIFIGURE, WAITBAR, DRAWNOW, CLOSE.
    narginchk(1, inf);
    d = matlibre_uicomposant('uiprogressdlg', f, varargin{:});
end
