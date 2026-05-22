#ifndef KVSTORE_HPP
#define KVSTORE_HPP

namespace Database {
    template<typename KeyType, typename ValueType>
    class PersistentKvStore {

    public:
        /** Fetches the value stored for the `key`. If not found then exception of type `DBException` */
        virtual ValueType get ( const KeyType& key ) const = 0;

        /** Add a pair `{key, val}` in database. If `key` already present, override the corresponding value with `val`. */
        virtual void put ( const KeyType& key, const ValueType& val ) = 0;

        /** Make a checkpoint for the current state of the database. 
         * @returns the index of newly created checkpoint */
        virtual int commit() = 0;

        /** @returns 'true' if `key` exists in the database
         *           'false' if `key` does not exist in the database */ 
        virtual bool exists ( const KeyType& key ) const = 0;

        /** Removes `key` from the database */
        virtual void del ( const KeyType& key) = 0;

        /** Resotres the version of database specified by `versionIndex` */
        virtual void restore ( int versionIndex ) = 0;
    };
};

#endif