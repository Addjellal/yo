function closeAll(varargin)
%CLOSEALL Ferme les dictionnaires de données ouverts.
%   SIMULINK.DATA.DICTIONARY.CLOSEALL les ferme tous, refusé si l'un
%   porte des changements non écrits ; CLOSEALL('-save') les écrit
%   d'abord, CLOSEALL('-discard') les défait. CLOSEALL('donnees.sldd')
%   ne ferme que ceux de ce nom, sans dossier, avec les mêmes options.
%   Les objets qui les désignaient n'ouvrent plus sur rien.
%
%   Exemple :
%      f = [tempname() '.sldd'];
%      dd = Simulink.data.dictionary.create(f);
%      addEntry(getSection(dd, 'Other Data'), 'note', 'brouillon');
%      Simulink.data.dictionary.closeAll('-discard');
%      isempty(Simulink.data.dictionary.getOpenDictionaryPaths)   % true
%      delete(f);
%
%   Voir aussi SIMULINK.DATA.DICTIONARY.OPEN, SIMULINK.DATA.DICTIONARY.
    mode = '';
    fichier = '';
    for k = 1:numel(varargin)
        a = char(varargin{k});
        if any(strcmpi(a, {'-save', '-discard'}))
            mode = lower(a);
        else
            fichier = a;
        end
    end
    if ~isempty(fileparts(fichier))
        error('SLDD:sldd:InvalidFileName', ...
              ['CLOSEALL(FICHIER) : FICHIER est le nom du dictionnaire, sans son dossier ; pas ' ...
               '''%s''.'], fichier);
    end
    if isempty(fichier)
        chemins = Simulink.data.dictionary.getOpenDictionaryPaths();
    else
        chemins = Simulink.data.dictionary.getOpenDictionaryPaths(fichier);
    end
    matlibre_sl_dictionnaire('fermer', reshape(chemins, 1, []), mode);
end
