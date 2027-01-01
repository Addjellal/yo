function sortie = codegen(varargin)
%CODEGEN Traduit une fonction MATLAB en C.
%   CODEGEN('f') traduit f en supposant des entrées scalaires double.
%   CODEGEN('f','-args',{...}) donne le type et la taille de chaque entrée :
%   chaque case du tableau est un exemple de valeur, dont la classe et les
%   dimensions décident du C produit.
%   codegen OPTIONS f -args {0, ones(3,5)} -nargout 2 est la même chose en
%   syntaxe de commande. Les exemples s'évaluent chez l'appelant : ils
%   peuvent en nommer les variables.
%
%   Options, reprises de MATLAB Coder :
%      '-args' EXEMPLES   types et tailles des entrées
%      '-o' NOM           nom de base des fichiers écrits
%      '-d' DOSSIER       dossier de sortie (défaut : le dossier courant)
%      '-nargout' N       nombre de sorties à produire
%      '-lang:c'          langage C (défaut)
%      '-lang:c++'        langage C++, en-tête extern "C"
%      '-config:lib'      les sources d'une bibliothèque (défaut)
%      '-config:exe'      ajoute un main de démonstration
%      '-config' MODE     la même chose, MODE valant 'lib' ou 'exe'
%      '-function' f      la fonction à traduire, si elle n'est pas nommée seule
%      '-report'          rend la structure du résultat au lieu d'écrire
%      '-c'               n'écrit que les sources, sans compiler
%
%   Le C produit n'alloue rien : les tableaux sont de taille fixe, rangés
%   par colonnes comme en MATLAB, et les conversions entières saturent.
%
%   Les entrées complexes se déclarent avec COMPLEX : la classe et la
%   complexité de l'exemple décident du C produit. Un complexe devient une
%   structure matlibre_cplx de deux double, définie dans l'en-tête.
%
%   Exemple :
%      % La fonction a traduire doit exister sur le chemin : on l'ecrit.
%      f = fopen('carreDeTest.m', 'w');
%      fprintf(f, 'function y = carreDeTest(x)\n  y = x * x;\nend\n');
%      fclose(f);
%      r = codegen('carreDeTest', '-args', {0}, '-report');
%      contains(r.source, 'double carreDeTest(double x)')     % 1
%
%   Voir aussi CODEGENBUILD, CODER.TYPEOF.
    if isempty(varargin)
        error('coder:codegen:noFunction', 'Specify the name of a function to translate.');
    end
    % « codegen options fun -args inputs » : la fonction est le premier mot
    % qui n'est ni une option ni sa valeur.
    valuees = {'-args', '-o', '-d', '-nargout', '-config'};
    k = 1;
    while k <= numel(varargin) && estOption(varargin{k}) && ...
          ~strcmpi(char(varargin{k}), '-function')
        k = k + 1 + any(strcmpi(char(varargin{k}), valuees));
    end
    nommee = k;
    if k <= numel(varargin) && estOption(varargin{k}), nommee = k + 1; end
    if nommee > numel(varargin)
        error('coder:codegen:noFunction', 'Specify the name of a function to translate.');
    end
    varargin = [varargin(nommee), varargin(1:k - 1), varargin(nommee + 1:end)];
    % CODEGEN traduit une fonction qui existe sur le chemin : il lui faut
    % donc un nom. Une poignee nommee — « @carre » — en porte un et se
    % laisse lire ; une poignee anonyme n'en a pas, et le dire vaut mieux
    % que d'echouer sur une conversion en char.
    if isa(varargin{1}, 'function_handle')
        texte = func2str(varargin{1});
        if ~isempty(texte) && texte(1) == '@' && isempty(strfind(texte, '('))
            nom = texte(2:end);
        elseif ~isempty(texte) && texte(1) == '@'
            error('coder:codegen:anonyme', ...
                  ['CODEGEN translates a function on the path, not an anonymous ' ...
                   'function: it has no name to translate. Write it ' ...
                   'in a .m file and give its name.']);
        else
            nom = texte;
        end
    else
        nom = char(varargin{1});
    end
    exemples = {};
    dossier = pwd();
    base = '';
    nSorties = 1;
    langage = 'c';
    configuration = 'lib';
    rapport = false;
    ecrire = true;
    k = 2;
    while k <= numel(varargin)
        option = char(varargin{k});
        switch lower(option)
            case '-args'
                exemples = varargin{k + 1};
                if ischar(exemples) || isstring(exemples)
                    exemples = evalin('caller', char(exemples));
                end
                if ~iscell(exemples), exemples = {exemples}; end
                k = k + 2;
            case '-o'
                base = char(varargin{k + 1});
                k = k + 2;
            case '-d'
                dossier = char(varargin{k + 1});
                k = k + 2;
            case '-nargout'
                nSorties = varargin{k + 1};
                if ischar(nSorties) || isstring(nSorties)
                    nSorties = str2double(nSorties);
                end
                k = k + 2;
            case '-config'
                configuration = char(varargin{k + 1});
                k = k + 2;
            case {'-config:lib', '-config:exe'}
                configuration = option(9:end);
                k = k + 1;
            case '-lang:c'
                langage = 'c'; k = k + 1;
            case {'-lang:c++', '-lang:cpp'}
                langage = 'c++'; k = k + 1;
            case '-report'
                rapport = true; ecrire = false; k = k + 1;
            case '-c'
                ecrire = true; k = k + 1;
            otherwise
                error('coder:codegen:unknownOption', ...
                      'Unrecognized option ''%s''.', option);
        end
    end
    if isempty(exemples)
        % Sans -args, on suppose des scalaires double : le nombre d'entrées
        % vient de la signature de la fonction.
        n = nargin_de(nom);
        exemples = cell(1, n);
        for i = 1:n, exemples{i} = 0; end
    end
    options = struct('nargout', nSorties, 'langage', langage, 'prefixe', '', ...
                     'principal', strcmpi(configuration, 'exe'));
    resultat = matlibre_codegen(nom, exemples, options);
    if isempty(base), base = resultat.fonctions{1}; end
    resultat.fichierSource = fullfile(dossier, [base '.' langageExtension(langage)]);
    resultat.fichierEntete = fullfile(dossier, [base '.h']);
    if ecrire
        ecrireFichier(resultat.fichierSource, resultat.source);
        ecrireFichier(resultat.fichierEntete, resultat.entete);
    end
    if rapport || nargout > 0
        sortie = resultat;
    else
        fprintf('Code generation successful: %s\n', resultat.fichierSource);
    end
end

function oui = estOption(argument)
    oui = (ischar(argument) || isstring(argument)) && startsWith(argument, '-');
end

function e = langageExtension(langage)
    if strcmp(langage, 'c++'), e = 'cpp'; else, e = 'c'; end
end

function ecrireFichier(chemin, texte)
    f = fopen(chemin, 'w');
    if f < 0
        error('coder:codegen:cannotWrite', 'Unable to write ''%s''.', chemin);
    end
    fprintf(f, '%s', texte);
    fclose(f);
end

function n = nargin_de(nom)
    chemin = which(nom);
    if isempty(chemin)
        error('coder:codegen:notFound', 'Function ''%s'' not found.', nom);
    end
    texte = fileread(chemin);
    lignes = strsplit(texte, sprintf('\n'));
    n = 0;
    for k = 1:numel(lignes)
        ligne = strtrim(lignes{k});
        if strncmp(ligne, 'function', 8)
            ouvrante = strfind(ligne, '(');
            fermante = strfind(ligne, ')');
            if isempty(ouvrante), n = 0; return, end
            liste = strtrim(ligne(ouvrante(1) + 1:fermante(end) - 1));
            if isempty(liste), n = 0; return, end
            n = numel(strsplit(liste, ','));
            return
        end
    end
end
