#ifndef TRIE_BASED_KVSTORE_HPP
#define TRIE_BASED_KVSTORE_HPP

#include "kvstore.hpp"
#include "dbexception.hpp"

#include <unordered_map>
#include <vector>
#include <memory>
#include <string>
#include <algorithm>
#include <cassert>
#include <type_traits>

namespace Database
{
    template <typename KeyType, typename ValueType>
    class TrieBasedKvStore : PersistentKvStore<KeyType, ValueType>
    {
    private:
        struct Node
        {
            int m_id{};
            int index{-1};
            bool isEnd{};
            std::unordered_map<char, std::shared_ptr<Node>> children{};

            Node(int id, int _index = -1, bool _isEnd = false)
                : m_id{id}, index{_index}, isEnd{_isEnd}
            {
            }
        };

        int m_totalNodes{};
        std::vector<ValueType> m_storage;
        std::vector<std::shared_ptr<Node>> m_versions;
        std::shared_ptr<Node> m_currentRoot;

        std::string serializeKey(const KeyType &key) const;
        std::shared_ptr<Node> insert(std::shared_ptr<Node> node, std::string_view word, int index, const ValueType &val);
        std::shared_ptr<Node> remove(std::shared_ptr<Node> node, const std::string &key, int index);

    public:
        ValueType get(const KeyType &key) const override;
        void put(const KeyType &key, const ValueType &val) override;
        int commit() override;
        bool exists(const KeyType &key) const override;
        void del(const KeyType &key) override;
        void restore(int versionIndex) override;
    };

    template <typename KeyType, typename ValueType>
    ValueType TrieBasedKvStore<KeyType, ValueType>::get(const KeyType &key) const
    {
        std::string keyStr = serializeKey(key);
        std::shared_ptr<Node> node = m_currentRoot;

        for (char ch : keyStr)
        {
            if (!node || node->children.find(ch) == node->children.end())
            {
                throw DBException{"Key not found"};
            }
            node = node->children.at(ch);
        }

        if (node && node->isEnd && (node->index) != -1)
        {
            return m_storage[node->index];
        }

        throw DBException{"Key not found"};
    }

    template <typename KeyType, typename ValueType>
    void TrieBasedKvStore<KeyType, ValueType>::put(const KeyType &key, const ValueType &val)
    {
        std::string keyStr = serializeKey(key);
        m_currentRoot = insert(m_currentRoot, std::move(keyStr), 0, val);
    }

    template <typename KeyType, typename ValueType>
    int TrieBasedKvStore<KeyType, ValueType>::commit()
    {
        m_versions.push_back(m_currentRoot);
        return static_cast<int>(m_versions.size() - 1);
    }

    template <typename KeyType, typename ValueType>
    bool TrieBasedKvStore<KeyType, ValueType>::exists(const KeyType &key) const
    {
        std::string keyStr = serializeKey(key);

        std::shared_ptr<Node> node = m_currentRoot;
        for (char ch : keyStr)
        {
            if (!node || node->children.find(ch) == node->children.end())
            {
                return false;
            }
            node = node->children.at(ch);
        }

        return node && node->isEnd && (node->index) != -1;
    }

    template <typename KeyType, typename ValueType>
    void TrieBasedKvStore<KeyType, ValueType>::del(const KeyType &key)
    {
        std::string keyStr = serializeKey(key);
        m_currentRoot = remove(m_currentRoot, std::move(keyStr), 0);
    }

    template <typename KeyType, typename ValueType>
    void TrieBasedKvStore<KeyType, ValueType>::restore(int versionIndex)
    {
        int currSize = static_cast<int>(m_versions.size());
        if (versionIndex < 0 || versionIndex >= currSize )
        {
            throw DBException{"version not valid"};
        }

        // Save current state as a new version before restoring
        m_versions.push_back(m_currentRoot);

        // Set current root to a copy of the selected version's root
        m_currentRoot = m_versions[versionIndex];
    }

    template <typename KeyType, typename ValueType>
    std::shared_ptr<typename TrieBasedKvStore<KeyType, ValueType>::Node> TrieBasedKvStore<KeyType, ValueType>::remove(std::shared_ptr<Node> node, const std::string &key, int index)
    {
        if (!node)
            return nullptr;
        std::shared_ptr<Node> newNode = std::make_shared<Node>(*node);
        ++m_totalNodes;
        newNode->m_id = m_totalNodes;

        if (index == static_cast<int>(key.size()))
        {
            if (!(newNode->isEnd))
                return newNode; // key doesn't exist
            newNode->isEnd = false;
            newNode->index = -1;
            if (newNode->children.empty())
            {
                return nullptr;
            }
            return newNode;
        }

        char ch = key[index];
        if (newNode->children.find(ch) == newNode->children.end())
        {
            return newNode;
        }
        auto removed = remove(newNode->children[ch], key, index + 1);
        if (removed)
        {
            newNode->children[ch] = removed;
        }
        else
        {
            newNode->children.erase(ch);
            if (index != 0 && newNode->children.empty() && (newNode->index) == -1)
            {
                return nullptr;
            }
        }
        return newNode;
    }

    template <typename KeyType, typename ValueType>
    std::string TrieBasedKvStore<KeyType, ValueType>::serializeKey(const KeyType &key) const
    {
        if constexpr (std::is_same_v<KeyType, std::string>)
        {
            return key;
        }
        else if constexpr (std::is_convertible_v<KeyType, std::string>)
        {
            return std::string(key);
        }
        else
        {
            try
            {
                return std::to_string(key);
            }
            catch (...)
            {
                throw DBException{"Error in key serializaion"};
            }
        }
    }

    template <typename KeyType, typename ValueType>
    inline std::shared_ptr<typename TrieBasedKvStore<KeyType, ValueType>::Node> TrieBasedKvStore<KeyType, ValueType>::insert(std::shared_ptr<typename TrieBasedKvStore<KeyType, ValueType>::Node> node, std::string_view word, int index, const ValueType &val)
    {
        if (!node)
        {
            ++m_totalNodes;
            node = std::make_shared<Node>(m_totalNodes);
        }
        std::shared_ptr<Node> newNode = std::make_shared<Node>(*node);
        ++m_totalNodes;
        newNode->m_id = m_totalNodes;

        if (index == static_cast<int>(word.size()))
        {
            // put the word in storage
            m_storage.push_back(val);
            newNode->isEnd = true;
            newNode->index = static_cast<int>(m_storage.size()) - 1;
            return newNode;
        }

        char ch = word[index];
        auto inserted = insert(newNode->children[ch], word, index + 1, val);
        assert(inserted && "insert returned null");
        newNode->children[ch] = inserted;
        return newNode;
    }
};

#endif