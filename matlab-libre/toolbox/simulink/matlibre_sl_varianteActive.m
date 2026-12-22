function [k, choix, types, noms] = matlibre_sl_varianteActive(interne, p, chemin)
%MATLIBRE_SL_VARIANTEACTIVE La variante active d'un sous-système à variantes.
%   [K,CHOIX,TYPES,NOMS] = MATLIBRE_SL_VARIANTEACTIVE(INTERNE,P,CHEMIN)
%   rend CHOIX, les rangs des variantes parmi les blocs du modèle INTERNE,
%   K, celle de CHOIX dont la condition VariantControl est vraie — 0 si
%   aucune ne l'est et que P l'admet (AllowZeroVariantControls) —, les TYPES
%   de tous ses blocs, et NOMS, les chemins des variantes. P porte les
%   paramètres du sous-système, CHEMIN son nom dans les erreurs.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      m = add_block(new_system('m'), 'subsystem', 'A', 'VariantControl', 'false', ...
%                    'Model', new_system('a'));
%      m = add_block(m, 'subsystem', 'B', 'VariantControl', 'true', ...
%                    'Model', new_system('b'));
%      matlibre_sl_varianteActive(m, struct(), 'm')          % 2
%
%   Voir aussi MATLIBRE_SL_VARIANTES, MATLIBRE_SL_APLATIR.
    types = cellfun(@(b) typeCanonique(b.type), interne.blocs, 'UniformOutput', false);
    choix = find(ismember(types, {'subsystem', 'modelreference', 'subsystemreference'}));
    autres = find(~ismember(types, {'subsystem', 'modelreference', 'subsystemreference', ...
                                    'inport', 'outport'}));
    if ~isempty(autres)
        error('Simulink:Variants:InvalidBlockInVariant', ...
              ['Variant subsystem ''%s'' contains only its ports and its ' ...
               'variant choices; ''%s'' (%s) is not allowed there.'], chemin, ...
              char(interne.blocs{autres(1)}.nom), types{autres(1)});
    end
    if isempty(choix)
        error('Simulink:Variants:NoVariantChoices', ...
              ['Variant subsystem ''%s'' has no variant choices: add ' ...
               'subsystems to it, each with its VariantControl condition.'], chemin);
    end
    controles = cell(1, numel(choix));
    noms = cell(1, numel(choix));
    for i = 1:numel(choix)
        b = interne.blocs{choix(i)};
        controles{i} = char(lireParametre(b.parametres, 'VariantControl', ''));
        noms{i} = [chemin '/' char(b.nom)];
    end
    k = matlibre_sl_variantes('choisir', controles, ...
                              char(lireParametre(p, 'VariantControlMode', 'expression')), ...
                              char(lireParametre(p, 'LabelModeActiveChoice', '')), ...
                              strcmpi(char(lireParametre(p, 'AllowZeroVariantControls', ...
                                                         'off')), 'on'), chemin, noms);
end

function t = typeCanonique(type)
    try
        entree = matlibre_sl_catalogue('type', type);
        t = entree.type;
    catch
        t = char(type);
    end
end

function v = lireParametre(p, nom, defaut)
    v = defaut;
    for champ = fieldnames(p).'
        if strcmpi(champ{1}, nom)
            v = p.(champ{1});
            return
        end
    end
end
